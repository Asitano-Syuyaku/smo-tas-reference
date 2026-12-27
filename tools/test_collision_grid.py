"""Compare CPU and OpenCL collision queries on synthetic meshes, without RomFS."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROBE = r'''
#include "geom.hpp"
#include <cstdio>
int main(int argc, char** argv) {
    const auto mesh = kfrgeo::Mesh::load(argv[1]);
    for (int i = -2; i <= 50; ++i) {
        for (double dx : {-0.001, 0., 0.001, 25., 64., 115.}) {
            double x = 4096 + i*128 + dx;
#ifdef TREE
            std::vector<uint32_t> ids;
            mesh.collect({x-185,-185,4096-185},{x+185,185,4096+185},ids);
            for (auto id : ids) std::printf("%u ", id);
#else
            for (auto h : mesh.sphere({x,10,4096},55))
                std::printf("%u:%a ", h.face, h.depth);
#endif
            std::puts("");
        }
    }
}
'''


@unittest.skipUnless(os.environ.get("SMO_TEST_CL"), "set SMO_TEST_CL=gpu or cpu for OpenCL")
class CollisionGridTest(unittest.TestCase):
    def test_queries(self):
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            # 300 overlapping faces force the dense-cell fallback. The other
            # faces straddle cell edges and the KFR grid's lower X bound.
            positions = [4096 + i*128 for i in range(-2, 51)] + [8192]*300
            with (work/"mesh").open("wb") as f:
                f.write(struct.pack("<8sIII5f", b"KFRKCL1", 1, 0, len(positions), 0,0,0,1,0))
                k = 0.5**0.5
                for i, x in enumerate(positions):
                    f.write(struct.pack("<16f2I", x,0,4096, 0,1,0, -1,0,0, 0,0,-1, k,0,k, 50*k,i,7))
            (work/"probe.cpp").write_text(PROBE)
            for mode in ("kfr-cascade", "tree-triple"):
                src = ROOT / "research" / mode / "simulator/src"
                cmd = [os.environ.get("CXX", "c++"), "-std=c++20", "-O2", "-ffp-contract=off",
                       "-I", src, "probe.cpp", "-o", "probe"]
                if mode == "tree-triple":
                    cmd.append("-DTREE")
                def run(flags):
                    subprocess.run([*cmd, *flags], cwd=work, check=True)
                    return subprocess.check_output([work/"probe", "mesh"], cwd=work)
                cpu = run([])
                self.assertTrue(cpu.strip())
                flags = ["-DSMO_OPENCL", "-lOpenCL"]
                if os.environ["SMO_TEST_CL"] == "cpu":
                    flags.append("-DSMO_OPENCL_TEST_CPU")
                self.assertEqual(cpu, run(flags), mode)


if __name__ == "__main__":
    unittest.main()
