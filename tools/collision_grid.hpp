#pragma once
// Optional broad phase. Keep the original BVH leaf order and all narrow-phase tests.
#define CL_HPP_TARGET_OPENCL_VERSION 120
#define CL_HPP_MINIMUM_OPENCL_VERSION 120
#define CL_HPP_ENABLE_EXCEPTIONS
#include <CL/opencl.hpp>
#include <algorithm>
#include <array>
#include <stdexcept>
#include <vector>
#include <cmath>
#include <iostream>

namespace kfrgeo {
class CollisionGrid {
    static constexpr int side = 96, height = 24, cell = 128, stride = 33;
    static constexpr int cells = side * side * height;
    std::array<int, 3> origin{};
    std::vector<cl_uint> leaves;

    // One work item per cell. BVH nodes are in preorder. The skip link is
    // the first node after a subtree, so traversal needs no per-thread stack.
    static constexpr auto source = R"CLC(
    kernel void collect(global const int8 *nodes, int end, global uint *out,
                        int side, int stride) {
        int id = get_global_id(0);
        int3 cell = (int3)(id % side, id / (side * side), (id / side) % side);
        global uint *row = out + id * stride;
        int count = 0;
        for (int i = 0; i < end;) {
            int8 n = nodes[i];
            if (any(cell < n.s012) || any(cell > n.s345)) {
                i = n.s6;
                continue;
            }
            if (n.s7) {
                if (++count == stride) break;
                row[count] = i;
            }
            ++i;
        }
        row[0] = count;
    }
    )CLC";

public:
    template<class Nodes>
    void build(const Nodes& nodes, std::array<int, 3> start, int padding) {
        origin = start;
        // Inflate by an extra unit before quantizing outwards. No FP math
        // on the device, including for cells at negative coordinates.
        auto quantize = [&](double value, int axis) {
            return int(std::clamp(std::floor(value / cell), -1e8, 1e8)) - origin[axis];
        };
        std::vector<std::array<cl_int, 8>> boxes(nodes.size());
        auto pack = [&](auto& self, int i, int skip) -> void {
            const auto& n = nodes[i];
            const auto& b = n.box;
            double r = padding + 1;
            boxes[i] = {quantize(b.lo.x-r,0), quantize(b.lo.y-r,1), quantize(b.lo.z-r,2),
                        quantize(b.hi.x+r,0), quantize(b.hi.y+r,1), quantize(b.hi.z+r,2),
                        skip, !n.left};
            if (n.left) {
                self(self, n.left, n.right);
                self(self, n.right, skip);
            }
        };
        pack(pack, 0, int(nodes.size()));
        std::vector<cl::Platform> platforms;
        cl::Platform::get(&platforms);
        for (auto& platform : platforms) {
            std::vector<cl::Device> devices;
#ifdef SMO_OPENCL_TEST_CPU
            platform.getDevices(CL_DEVICE_TYPE_CPU, &devices);
#else
            platform.getDevices(CL_DEVICE_TYPE_GPU, &devices);
#endif
            if (devices.empty()) continue;
            const auto& device = devices.front();
            cl::Context context(device);
            cl::CommandQueue queue(context, device);
            cl::Program program(context, source);
            try {
                program.build("-cl-std=CL1.2");
            } catch (const cl::Error&) {
                throw std::runtime_error(program.getBuildInfo<CL_PROGRAM_BUILD_LOG>(device));
            }
            leaves.resize(cells * stride);
            cl::Buffer input(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
                             boxes.size() * sizeof(boxes[0]), boxes.data());
            cl::Buffer output(context, CL_MEM_WRITE_ONLY, leaves.size() * sizeof(cl_uint));
            cl::Kernel kernel(program, "collect");
            kernel.setArg(0, input);
            kernel.setArg(1, cl_int(nodes.size()));
            kernel.setArg(2, output);
            kernel.setArg(3, side);
            kernel.setArg(4, stride);
            queue.enqueueNDRangeKernel(kernel, cl::NullRange, cl::NDRange(cells));
            queue.enqueueReadBuffer(output, CL_TRUE, 0, leaves.size()*sizeof(cl_uint), leaves.data());
            std::cerr << "OpenCL collision grid: " << device.getInfo<CL_DEVICE_NAME>() << '\n';
            return;
        }
        throw std::runtime_error("No OpenCL GPU available");
    }

    template<class Point, class Visit>
    bool query(Point p, Visit visit) const {
        if (leaves.empty()) return false;
        double x = std::floor(p.x/cell) - origin[0], y = std::floor(p.y/cell) - origin[1],
               z = std::floor(p.z/cell) - origin[2];
        if (!(x>=0 && x<side && y>=0 && y<height && z>=0 && z<side)) return false;
        const auto* row = leaves.data() + ((int(y)*side + int(z))*side + int(x))*stride;
        if (row[0] >= stride) return false;  // Dense cell: retry with the full BVH.
        for (unsigned j=1; j<=row[0]; ++j) visit(row[j]);
        return true;
    }
};
}
