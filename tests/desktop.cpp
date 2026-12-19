// Native preview uses the firmware's renderer and hit testing, without Arduino.
#include "../src/graphics/Screen.h"
#include "../src/audio/Cue.h"
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
using namespace atc;

void testAudio() {
    cue::Chime sound;
    sound.init();
    for (int count : {cue::selectionBlocks, cue::testBlocks}) {
        assert(sound.block(0,count)[0].left == 0);
        assert(sound.block(count-1,count)[cue::frames-1].left == 0);
        for (int n=0; n<count; ++n) {
            const auto& block=sound.block(n,count);
            assert(block[2].left || block[4].left || block[6].left);
            int crossings=0, peak=0;
            for (int i=0; i<cue::frames; ++i) {
                assert(block[i].left == block[i].right);
                peak=std::max(peak,std::abs(int(block[i].left)));
                if (i && block[i-1].left<=0 && block[i].left>0) ++crossings;
            }
            assert(peak <= cue::peak && peak>cue::peak*9/10);
            assert(crossings == (n<count/2 ? 9 : 13));
        }
    }
}

void test(Screen screen) {
    testAudio();
    for (Point target : Targets) {
        assert(!SpeakerButton.contains(int(target.x), int(target.y), 23));
        assert(!BackButton.contains(int(target.x), int(target.y), 23));
    }
    std::vector<Color> baseline(Width*Height);
    std::vector<Color> panel(Width*Height);
    auto transfer=[&]() {
        screen.changed.visit([&](Box b) {
            assert(b.x>=0 && b.y>=0 && b.x+b.w<=Width && b.y+b.h<=Height && b.h<=16);
            for(int y=b.y;y<b.y+b.h;++y) {
                int start=y*Width+b.x;
                memcpy(panel.data()+start,screen.frame+start,b.w*sizeof(Color));
            }
        });
    };
    Screen reference{baseline.data(),screen.map};
    for (uint32_t ms=0;ms<DemoPeriodMs;ms+=250) {
        Scene s(ms);
        for (int i=0;i<FlightCount;++i) {
            const auto& f=s.flights[i];
            assert(f.pos.x>12 && f.pos.x<Width-12 && f.pos.y>=MapTop+12 && f.pos.y<MapBottom-12);
            assert(f.label.x>=0 && f.label.x+f.label.w<=Width);
            assert(f.label.y>=MapTop && f.label.y+f.label.h<=MapBottom);
            assert(s.hit(int(f.pos.x),int(f.pos.y),-1)==i);
            assert(s.hit(f.label.x+42,f.label.y+16,(i+1)%3)==i);
            assert(s.hit(i*160+80,245,-1)==i);
            assert(s.hit(450,245,i)==-1);
            assert(s.hit(1,210,i)==-1);
            for (int j=0;j<FlightCount;++j) {
                if (i==j) continue;
                const auto& b=s.flights[j].label;
                assert(!b.contains(int(f.pos.x),int(f.pos.y),12));
                assert(b.x+b.w<=f.label.x || b.x>=f.label.x+f.label.w ||
                       b.y+b.h<=f.label.y || b.y>=f.label.y+f.label.h);
            }
        }
        int id=int(ms/250)%4-1;
        screen.paint(s,id);
        transfer();
        // A partial refresh can skip the header and footer if values are unchanged.
        Scene next(ms+1);
        screen.paint(next,id,false,false);
        transfer();
        reference.invalid=true;
        reference.paint(next,id);
        assert(panel==baseline);
    }
    for (int k=0;k<=5;++k) screen.testPattern(k,120000,7100000);
    std::fill(panel.begin(),panel.end(),0);
    screen.paint(Scene(0),-1,false,false);
    transfer();
    reference.invalid=true;
    reference.paint(Scene(0),-1);
    assert(panel==baseline);
    fprintf(stderr,"Both audio cues and 120 scene samples passed, including flight positions, touch and partial redraw.\n");
}

int main(int argc,char** argv) {
    std::vector<Color> fb(Width*Height),map(Width*Height);
    Screen screen{fb.data(),map.data()};
    screen.begin();
    if (argc>1 && strcmp(argv[1],"--test")==0) {
        test(screen);
        return 0;
    }
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    // The host sends a simulation time, a selected flight, and an optional tap.
    unsigned ms; int selected,x,y;
    std::vector<unsigned char> rgb8(Width*Height*3);
    while (scanf("%u%d%d%d",&ms,&selected,&x,&y)==4) {
        if (selected < -1 || selected>8) return 1;
        Scene scene(ms);
        if (selected>=FlightCount) screen.testPattern(selected-FlightCount,165888,7602176);
        else {
            if (x>=0) selected=scene.hit(x,y,selected);
            screen.paint(scene,selected);
        }
        for (int i=0;i<Width*Height;++i) {
            rgb8[i*3]=(fb[i]>>11)*255/31;
            rgb8[i*3+1]=((fb[i]>>5)&63)*255/63;
            rgb8[i*3+2]=(fb[i]&31)*255/31;
        }
        printf("%d\n",selected);
        fwrite(rgb8.data(),1,rgb8.size(),stdout);
        fflush(stdout);
    }
}
