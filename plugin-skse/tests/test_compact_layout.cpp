// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "soulledger/ui/CompactLayout.h"
#include <cstdlib>
#include <iostream>
using namespace SoulLedger::UI;
int checks=0;
void require(bool value,const char* why) { ++checks; if(!value) { std::cerr<<why<<'\n';std::exit(1); } }
int main() {
    require(CompactLayout::Columns(1700,448,448,640,12.8f,512)==3,"wide: three usable columns");
    require(CompactLayout::Columns(1400,448,448,640,12.8f,512)==2,"medium: selection tabs plus operation");
    require(CompactLayout::Columns(1000,448,448,640,12.8f,512)==1,"narrow: scrolling fallback");
    require(CompactLayout::Columns(1700,700,700,800,12.8f,700)<3,"measured long captions reduce columns");
    require(CompactLayout::ListHeight(0,16,57.6f,400)==90,"one complete control and padding even when empty");
    require(CompactLayout::ListHeight(115.2f,16,57.6f,400)==148,"two rows do not reserve a full page");
    require(CompactLayout::ListHeight(11520,16,57.6f,400)==400,"long lists stay bounded and scroll locally");
    require(CompactLayout::ListHeight(0,32,57.6f,1)==122,"real padding is independent of font");
    require(CompactLayout::FooterHeight(0,0)==0,"Settings inactive queue: no phantom action footer");
    require(CompactLayout::FooterHeight(0,125)>0,"Settings real queue controls reserve a footer");
    require(CompactLayout::FooterTop(300,1100,150)==950,"short/empty body: footer stays at the bottom");
    require(CompactLayout::FooterTop(950,1100,150)==950,"full body meets footer without overlap");
    require(CompactLayout::FooterTop(1000,1100,150)==1000,"overflow never rewinds across controls");
    require(CompactLayout::FooterTop(300,1100,CompactLayout::FooterHeight(100,0))==1000,"ready state has no disabled reason/future queue reservation");
    require(CompactLayout::FooterTop(300,1100,CompactLayout::FooterHeight(100,160))==840,"visible queue has its own lower budget");
    require(CompactLayout::FooterHeight(-1,0)==0,"unmeasured footer cannot reserve negative space");
    std::cout<<"HOST MODEL: explicit theme metrics, nominal caption minima; not ImGui/SMF rendering\n";
    for(int width:{1920,2560}) for(float font:{32.f,40.f,48.f}) {
        const float gap=.3f*font, frame=1.8f*font, pad=.5f*font, cell=.2f*font;
        const float w=.92f*width-1.3f*font;
        const float h=.9f*(width==1920?1080.f:1440.f);
        const auto columns=CompactLayout::Columns(w,14*font,14*font,20*font,.4f*font,16*font);
        const auto expected=width==1920 ? (font==32?3u:font==40?2u:1u) : (font==48?2u:3u);
        require(columns==expected,"responsive width under nominal metrics");
        for(bool queue:{false,true}) {
            const float footer=CompactLayout::FooterHeight(frame+2*(font+gap)+gap,queue?2*frame+gap:0);
            const float available=h-1.5f*font-2*pad-2*frame-gap;
            const float body=available-footer-2*cell-gap;
            require(body>ListViewportHeight(pad,frame,0),"body keeps a usable viewport after actions");
            require(body+2*cell+gap+footer<=available+.01f,"body plus reserved actions fits model viewport");
            const float list=CompactLayout::ListHeight(200*frame,pad,frame,body-2*frame);
            require(list>=2*pad+frame,"complete checkbox and real padding");
            std::cout<<"OFFLINE width="<<width<<" font="<<font<<" columns="<<columns<<" queue="<<queue
                <<" body="<<body<<" footer="<<footer<<" boundedList="<<list<<'\n';
        }
    }
    std::cout<<"PASS compact layout checks="<<checks<<"; no game, font rasterization or SMF execution\n";
}
