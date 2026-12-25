#include "../src/leaves.hpp"
#include <cassert>
#include <cmath>

int main() {
    treetriple::Tree tree;
    for (int f=1; f<154; ++f) tree.step(f);
    for (auto l:tree.leaves) assert(l.draws==0 && l.angle==0);

    // tt_cross.csv、接触の影響が出る前の6枚。
    for (int f=154; f<=243; ++f) tree.step(f);
    const float expected[]={-.778568f,-.082428f,-.286452f,-.617378f,-.087338f,-.061371f};
    for (int i=0; i<6; ++i)
        assert(std::abs(tree.leaves[i].angle-expected[i])<.00001f);

    for (int f=244; f<=246; ++f) tree.step(f);
    tree.step(247,1,185.9f);
    tree.step(248,1,208.8f);
    auto old=tree.leaves[1];
    assert(std::abs(old.angle+.192003f)<.0001f);
    tree.step(249,1,225.f,true);
    assert(tree.leaves[1].angle==old.angle && tree.leaves[1].draws==old.draws);
    assert(tree.leaves[0].draws==old.draws+1);
    tree.step(250);
    old.speed-=(225.f+100.f)*.12f/800.f+3.2f*225.f/700.f;
    old.tick(1,1);
    assert(std::abs(tree.leaves[1].angle-old.angle)<.00001f);
    assert(tree.leaves[1].kick==0 && tree.leaves[1].draws==old.draws);
}
