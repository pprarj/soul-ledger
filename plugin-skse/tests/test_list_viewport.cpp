// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra


#include "soulledger/ui/ListViewport.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {
int checks = 0, fixtures = 0, witnesses = 0;
void check(bool condition, const char* message) {
    ++checks;
    if (!condition) { std::cerr << "FAIL " << message << '\n'; std::exit(1); }
}
struct Rect {
    float x0, y0, x1, y1;
    Rect intersect(Rect r) const {
        return {std::max(x0,r.x0),std::max(y0,r.y0),std::min(x1,r.x1),std::min(y1,r.y1)};
    }
    bool contains(Rect r) const { return x0 <= r.x0 && y0 <= r.y0 && x1 >= r.x1 && y1 >= r.y1; }
    float height() const { return std::max(0.f,y1-y0); }
};
float scroll(float value, float maximum) { return std::floor(std::clamp(value,0.f,maximum)); }
struct Case { const char* name; float u, font, rootW, rootH, availableH; bool queue; };
struct Model {
    float pad, gap, frame, frameSpacing, wsH, areaH, listH, header;
    float wsMax, areaMax, listMax, rowStep, wsY, areaOffset, listWidth, x;
    Rect rootClip, columnClip;
    Model(const Case& c, bool columns, bool enchant, int cap, bool extraHeaders, int rows, int wraps, bool legacy) {
        pad=c.u; gap=.55f*c.u; frame=c.font+.8f*c.u; frameSpacing=frame+gap;
        const float listBudget=c.availableH-(c.queue ? std::min(11*c.u,.35f*c.availableH):0)-c.u;
        wsH=std::trunc(std::max(1.f,listBudget-3*c.u));
        const auto advance=[&](float h) { return std::trunc(h+gap); };
        // Header line heights, including baseline alignment and truncating ItemSize.
        header=advance(c.font)+advance(0)+advance(c.font)+advance(frame);
        if (!enchant) header+=advance(frame);
        if (enchant && cap==2) header+=advance(c.font); // synthetic wrapped summary
        if (extraHeaders) header+=advance(3*c.font)+advance(c.font); // notice/status
        // 3C first-pass WorkRect, no overfull content from a previous frame.
        // Input is explicit: later WorkRect growth and actual font wrapping are not measured.
        areaH=std::trunc(columns ? wsH-2*pad-.8f*c.u : .65f*listBudget);
        areaH=std::max(areaH,std::max(4.f,.5f*c.u-1));
        const float avail=areaH-2*pad-header;
        const float request=legacy ? std::max(1.f,avail) : SoulLedger::UI::ListViewportHeight(pad,frameSpacing,avail);
        listH=std::max(std::trunc(request),std::max(4.f,.5f*c.u-1));
        rowStep=advance(std::max(frame,wraps*c.font+.4f*c.u));
        const float content=rows ? rows*rowStep-gap : 0;
        listMax=std::max(0.f,content+2*pad-listH);
        areaMax=std::max(0.f,header+listH+2*pad-areaH);
        areaOffset=std::trunc(pad+(!columns && enchant ? areaH+gap : 0));
        wsMax=std::max(0.f,(columns ? areaH : 2*(areaH+gap)+listBudget)+2*pad-wsH);
        // U0 available.y is the pre-category budget. Tabs consume one frame + spacing.
        wsY=std::trunc(c.rootH-pad-c.availableH+frameSpacing);
        rootClip={1,1,c.rootW-1,c.rootH-1};
        const float wsW=c.rootW-2*pad;
        const float colW=columns ? (wsW-2*pad)/3.35f : wsW-2*pad;
        x=2*pad+(columns && enchant ? colW:0);
        listWidth=colW-2*pad-14; // default upstream scrollbar reserve, conservative
        columnClip={x,0,x+colW,c.rootH};
    }
    Rect clip(float sw,float sa,float sl,int row,Rect* box) const {
        const Rect workspace{pad,wsY+1,rootClip.x1-pad,wsY+wsH-1};
        const float ay=std::trunc(wsY+areaOffset-sw);
        const Rect area{x,ay+1,x+listWidth+2*pad,ay+areaH-1};
        const float ly=std::trunc(ay+pad+header-sa);
        const Rect list{x+pad,ly+1,x+pad+listWidth,ly+listH-1};
        const float by=std::trunc(ly+pad+row*rowStep-sl);
        *box={x+2*pad,by,x+2*pad+frame,by+frame};
        return list.intersect(area).intersect(workspace).intersect(rootClip).intersect(columnClip);
    }
    bool witness(int row) const {
        const float sl=scroll(pad+row*rowStep+frame/2-listH/2,listMax);
        const float sa=scroll(pad+header+pad+row*rowStep-sl+frame/2-areaH/2,areaMax);
        const float sw=scroll(areaOffset+pad+header-sa+pad+row*rowStep-sl+frame/2-wsH/2,wsMax);
        Rect box;const auto clipped=clip(sw,sa,sl,row,&box);
        std::cout << " witness row="<<row<<" scroll="<<sw<<','<<sa<<','<<sl
                  <<" checkbox=["<<box.x0<<','<<box.y0<<','<<box.x1<<','<<box.y1
                  <<"] clip=["<<clipped.x0<<','<<clipped.y0<<','<<clipped.x1<<','<<clipped.y1<<"]\n";
        return clipped.contains(box);
    }
};
}
int main() {
    using SoulLedger::UI::ListViewportHeight;
    check(ListViewportHeight(32,75.2f,-143)==140,"U0 ceil protects truncation");
    check(ListViewportHeight(32,75.2f,300)==300,"retain positive surplus");
    check(ListViewportHeight(32,67.2f,1)==132,"real padding independent of current font");
    const Case cases[]={
        {"U0-V",32,32,1177,648,319,false},
        {"U0-V-queue",32,32,1177,648,319,true},
        {"smaller-V",24,24,1177,648,319,false},
        {"larger-V",40,40,1177,648,319,false},
        {"smaller-3C",18,18,1800,1000,650,false},
        {"larger-3C",32,32,2560,1300,800,false},
        {"boundary-V",32,32,2559,1300,800,false},
        {"padding-not-font",32,24,1177,648,319,false}
    };
    for(const auto& c:cases) for(bool ench:{false,true}) for(int cap:{1,2})
    for(bool extra:{false,true}) for(int rows:{0,1,31}) {
        const bool columns=c.rootW-2*c.u>=78*c.u;
        Model m(c,columns,ench,cap,extra,rows,extra?3:1,false); ++fixtures;
        check(m.listH-2*m.pad>=m.frameSpacing,"viewport has padding plus interactive line and spacing");
        check(m.listWidth>=2*m.pad+m.frame,"checkbox fits horizontal clip");
        std::cout<<"MODEL "<<c.name<<" columns="<<(columns?3:1)<<" list="<<(ench?"EL":"IL")
                 <<" cap="<<cap<<" headers="<<extra<<" rows="<<rows<<" outer="<<m.listH
                 <<" padding="<<m.pad<<" frame="<<m.frame<<" maxScroll="<<m.wsMax<<','<<m.areaMax<<','<<m.listMax<<'\n';
        // At the beginning/middle/end, clipping can hide the row; never promise every
        // scroll position exposes an item. Check finite composed clips and report overlap.
        for(float phase:{0.f,.5f,1.f}) {
            Rect box;const auto clip=m.clip(scroll(phase*m.wsMax,m.wsMax),scroll(phase*m.areaMax,m.areaMax),scroll(phase*m.listMax,m.listMax),rows?static_cast<int>(phase*(rows-1)):0,&box);
            check(std::isfinite(clip.height()),"finite composed clip at start/middle/end");
            std::cout<<" phase="<<phase<<" clipHeight="<<clip.height()<<" full="<<(rows&&clip.contains(box))<<'\n';
        }
        if(rows) for(int row:std::vector<int>{0,rows/2,rows-1}) {
            check(m.witness(row),"existing scroll exposes complete checkbox through all ancestors");++witnesses;
        }
    }
    const Case& u0=cases[0];
    for(bool ench:{false,true}) {
        Model old(u0,false,ench,1,false,1,1,true);
        check(old.listH==15,"legacy request1 becomes upstream minimum15");
        check(old.listH-2<old.frame,"legacy inner clip cannot contain complete checkbox under any ancestor scroll");
    }
    std::cout<<"PASS conditional_upstream_model fixtures="<<fixtures<<" witnesses="<<witnesses<<" checks="<<checks
             <<"; not SMF execution; no game evidence\n";
}
