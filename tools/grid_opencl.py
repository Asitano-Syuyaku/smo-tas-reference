"""Batch template expansion using integer indexing and byte copies only."""
import math

import numpy as np
import pyopencl as cl


SOURCE = """
kernel void render(global const uchar *text, global const uint *offsets,
                   global const uint4 *parts, uint n, ulong start,
                   uint width, global uchar *out, global uint *sizes) {
    uint row = get_global_id(0);
    ulong id = start + row;
    uint pos = 0;
    for (uint p = 0; p < n; ++p) {
        uint4 part = parts[p];
        ulong step = ((ulong)part.w << 32) | part.z;
        uint index = part.x + (id / step) % part.y;
        for (uint j = offsets[index]; j < offsets[index+1]; ++j)
            out[row * width + pos++] = text[j];
    }
    sizes[row] = pos;
}
"""


def expand(template, slot, axes, device=None):
    if device is None:
        device = next((d for p in cl.get_platforms() for d in p.get_devices(cl.device_type.GPU)), None)
    if device is None or not device.endian_little:
        raise ValueError("リトルエンディアンの OpenCL GPU が必要です")
    ctx = cl.Context([device])
    queue = cl.CommandQueue(ctx)
    kernel = cl.Program(ctx, SOURCE).build().render
    text = bytearray()
    offsets = [0]

    def add(values, step):
        first = len(offsets) - 1
        for value in values:
            text.extend(str(value).encode("utf-8"))
            offsets.append(len(text))
        return first, len(values), step & 0xffffffff, step >> 32

    total = math.prod(map(len, axes.values()))
    if total >= 2**64:
        raise ValueError("GPU の候補 ID は 64 bit までです")
    strides = {}
    step = total
    for name, values in axes.items():
        step //= len(values)
        strides[name] = add(values, step)
    parts = []
    for i, token in enumerate(slot.split(template)):
        if token:
            parts.append(strides[token] if i % 2 else add([token], 1))
    width = max(1, sum(max(offsets[i+1] - offsets[i] for i in range(first, first+n))
                       for first, n, _, _ in parts))
    if max(width, len(text)) >= 2**32:
        raise ValueError("GPU の入力サイズは 4 GiB 未満です")
    batch = max(1, min(8192, (32 << 20) // width))
    out = np.empty((batch, width), dtype=np.uint8)
    sizes = np.empty(batch, dtype=np.uint32)
    flags = cl.mem_flags

    def upload(data):
        return cl.Buffer(ctx, flags.READ_ONLY | flags.COPY_HOST_PTR, hostbuf=data)

    inputs = [upload(text or b" "), upload(np.array(offsets, np.uint32)), upload(np.array(parts, np.uint32))]
    output = cl.Buffer(ctx, flags.WRITE_ONLY, out.nbytes)
    lengths = cl.Buffer(ctx, flags.WRITE_ONLY, sizes.nbytes)
    print(f"OpenCL input generation: {device.name}")
    for start in range(0, total, batch):
        n = min(batch, total - start)
        kernel(queue, (n,), None, *inputs, np.uint32(len(parts)), np.uint64(start),
               np.uint32(width), output, lengths)
        cl.enqueue_copy(queue, out[:n], output)
        cl.enqueue_copy(queue, sizes[:n], lengths)
        for i in range(n):
            yield out[i, :sizes[i]].tobytes()
