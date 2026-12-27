"""Binary64 constant-input air integration for X+iZ. Run directly for a CUDA self-test."""
from functools import lru_cache
from time import perf_counter

import numpy as np


_KERNEL = r"""
extern "C" __global__ void advance(const double* inputs, double* outputs, int n, int ticks) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    const double *s = inputs + i;
    double x = s[0], z = s[n], f = s[2*n], b = s[3*n];
    const double ax = s[4*n], az = s[5*n], limit = s[6*n];
    const double a = s[7*n], db = s[8*n];
    for (int j=0; j<ticks; ++j) {
        f += (f*a >= 0.0 ? 0.5 : 1.0)*a;
        b += db;
        f = f > limit ? limit : (f < -limit ? -limit : f);
        b = b > limit ? limit : (b < -limit ? -limit : b);
        x += ax*f - az*b;
        z += ax*b + az*f;
    }
    outputs[i] = x;
    outputs[n+i] = z;
}
"""


@lru_cache(maxsize=1)
def kernel():
    import cupy as cp
    return cp.RawKernel(_KERNEL, 'advance', options=('--fmad=false',))


def integrate(values, ticks, gpu=False):
    """Rows: x,z,forward,side,axis X/Z,cap,stick forward,side increment."""
    data = np.ascontiguousarray(values, dtype=np.float64)
    if data.ndim != 2 or data.shape[0] != 9 or not 0 <= ticks <= 2147483647:
        raise ValueError('expected 9 x N array and non-negative tick count')
    n = data.shape[1]
    if gpu and n:
        import cupy as cp
        out = cp.empty((2, n), dtype=cp.float64)
        kernel()(((n+255)//256,), (256,), (cp.asarray(data), out, np.int32(n), np.int32(ticks)))
        return out.get()
    x, z, f, b = data[:4].copy()
    ax, az, limit, a, db = data[4:]
    lower = -limit
    for _ in range(ticks):
        f += np.where(f*a >= 0, .5, 1.)*a
        b += db
        np.clip(f, lower, limit, out=f)
        np.clip(b, lower, limit, out=b)
        x += ax*f - az*b
        z += ax*b + az*f
    return np.stack((x,z))


def sample(n):
    rng = np.random.default_rng(127)
    angle, stick = rng.uniform(-np.pi, np.pi, (2,n))
    data = np.vstack((rng.uniform(-20000,20000,(2,n)), rng.uniform(-30,30,(2,n)),
                      np.cos(angle), np.sin(angle), rng.uniform(14,30,n),
                      np.cos(stick), .3*np.sin(stick)))
    data[2:4,:5] = [-30., -0., 0., 14., 30.]
    data[6,:5] = 14.
    data[7,:5] = [-1., 0., 1., -1., 1.]
    return data


if __name__ == '__main__':
    import cupy as cp
    print(cp.cuda.runtime.getDeviceProperties(0)['name'], flush=True)
    integrate(sample(17), 1, True)
    for n,ticks in [(20480,44), (262147,44), (1048576,44)]:
        data = sample(n)
        start = perf_counter()
        cpu = integrate(data,ticks)
        cpu_time = perf_counter()-start
        start = perf_counter()
        gpu = integrate(data,ticks,True)
        gpu_time = perf_counter()-start
        errors = np.count_nonzero(cpu.view(np.uint64) != gpu.view(np.uint64))
        print(n, 'CPU_ms', round(1000*cpu_time,3), 'GPU_ms', round(1000*gpu_time,3),
              'different_bits_in_values', errors, 'max_error', abs(cpu-gpu).max(), flush=True)
        if errors:
            raise RuntimeError('CPU/CUDA mismatch')
