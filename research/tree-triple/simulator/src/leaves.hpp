#pragma once
#include <array>
#include <cstdint>

namespace treetriple {
// Lost KFR, obj1184, scale 1. LunaKit Fix Leaf Wind の抽選は葉ごとに独立。
struct Leaf {
    float angle=0, speed=0, kick=0;
    uint32_t draws=0;
    static uint32_t mix(uint32_t x) {
        x ^= x>>16; x *= 0x85ebca6bu;
        x ^= x>>13; x *= 0xc2b2ae35u;
        return x^(x>>16);
    }
    void tick(uint32_t seed, unsigned index, float distance=-1, bool jump=false) {
        if(distance>=0) {
            speed -= (distance+100.f)*.12f/800.f;
            if(jump) {
                kick=distance/700.f;
                return; // 踏切Fは風を引かない
            }
        }
        speed -= 3.2f*kick;
        kick=0;
        speed -= .01f*angle;
        const auto u=mix(seed+0xC8AFDC84u+(8 * draws++ + index)*0x9e3779b9u);
        if(float(u>>9)/8388608.f<.05f) speed-=.05f;
        angle=.92f*angle+speed;
    }
};
struct Tree {
    std::array<Leaf,6> leaves{};
    uint32_t seed=1;
    int first=154;
    // distance は両sensor間の距離。非接地は -1。clip中は呼ばない。
    void step(int frame, int leaf=-1, float distance=-1, bool jump=false) {
        if(frame<first) return;
        for(int i=0;i<6;i++) leaves[i].tick(seed,i,i==leaf?distance:-1,jump);
    }
};
}
