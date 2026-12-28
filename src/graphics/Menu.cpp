#include "Menu.h"
#include <cstdio>

namespace atc {
namespace {
constexpr Color navy=rgb(0x071827), white=rgb(0xf1f8ff), soft=rgb(0xbad2e4), cyan=rgb(0x40dcff);
constexpr Color slate=rgb(0x123149), edge=rgb(0x31536d), amber=rgb(0xffc35c);
void center(Canvas& g,Box b,int baseline,const char* text,Font font,Color ink) {
    g.text(b.x+(b.w-g.measure(text,font))/2,baseline,text,font,ink);
}

void menuButton(Canvas& g,Box b,const char* label,bool primary=false) {
    g.roundRect(b,8,primary?cyan:slate);
    center(g,b,b.y+b.h/2+5,label,Font::Bold,primary?navy:white);
}

void star(Canvas& g,int x,int y,Color fill) {
    constexpr Point design[]={{0,-7},{2,-2},{7,-2},{3,1},{4,6},{0,3},{-4,6},{-3,1},{-7,-2},{-2,-2}};
    Point shape[10];
    for (int i=0;i<10;++i) shape[i]={x+design[i].x,y+design[i].y};
    g.polygon(shape,10,fill);
    for (int i=0;i<10;++i) {
        const auto a=shape[i],b=shape[(i+1)%10];
        g.line(a.x,a.y,b.x,b.y,fill);
    }
}

void shiftTile(Canvas& g,Box b,const Controls& ui,int id) {
    const bool active=ui.choice==id;
    const Color bg=active?rgb(0x0e3c50):rgb(0x0d263b);
    g.roundRect(b,10,active?cyan:edge);
    const int w=active?2:1;
    g.roundRect({b.x+w,b.y+w,b.w-2*w,b.h-2*w},10-w,bg);
    const int x=b.x+26;
    if (id%2) {
        g.dot(x,182,12,rgb(0xc1b4ff));
        g.dot(x+5,178,11,bg);
        g.dot(x+7,177,2,white);
        g.dot(x+12,182,1.2f,white);
    } else {
        g.dot(x,182,8,amber);
        for (int i=-1;i<=1;++i) for (int j=-1;j<=1;++j) if (i || j) {
            const int r=i && j?8:11;
            g.line(x+r*i,182+r*j,x+(r+3)*i,182+(r+3)*j,amber,2);
        }
    }
    g.text(b.x+50,180,id%2?"Night shift":"Day shift",Font::Title,active?white:soft);
    const int points=ui.career.best[id];
    char line[24]="Unplayed";
    if (points>=0) snprintf(line,sizeof(line),"Best  %d",points);
    g.text(b.x+50,198,line,Font::Small,active?cyan:soft);
    stars(g,b.x+165,182,Career::stars(points));
}

void career(Canvas& g,const Controls& ui) {
    const Career& c=ui.career;
    char label[48];
    g.text(16,26,"Career",Font::Title,white);
    g.text(16,45,c.rank(),Font::Bold,cyan);
    star(g,205,22,amber);
    snprintf(label,sizeof(label),"%d / 12",c.total());
    g.text(218,28,label,Font::Title,white);
    snprintf(label,sizeof(label),"%lu %s",static_cast<unsigned long>(c.shifts),c.shifts==1?"shift":"shifts");
    g.text(462-g.measure(label,Font::Bold),26,label,Font::Bold,soft);
    if (!ui.storageOK) snprintf(label,sizeof(label),"Storage unavailable");
    else if (c.total()==12) snprintf(label,sizeof(label),"Highest rank");
    else snprintf(label,sizeof(label),"Next rank at %d stars",3*(1+c.total()/3));
    g.text(462-g.measure(label,Font::Small),45,label,Font::Small,ui.storageOK?soft:amber);
    for (int id=0;id<ShiftChoices;++id) {
        const int y=54+id*32;
        g.roundRect({12,y,456,30},5,ui.choice==id?rgb(0x104257):slate);
        g.text(22,y+20,airportName(id),Font::Bold,white);
        g.text(130,y+20,shiftName(id),Font::Bold,id%2?rgb(0xc1b4ff):amber);
        const int points=c.best[id];
        stars(g,196,y+15,Career::stars(points));
        if (points<0) snprintf(label,sizeof(label),"Unplayed");
        else snprintf(label,sizeof(label),"%d / 700",points);
        g.text(327-g.measure(label,Font::Bold),y+20,label,Font::Bold,white);
        g.rect({338,y+5,1,20},edge);
        if (c.randomBest[id]<0) snprintf(label,sizeof(label),"Random   -");
        else snprintf(label,sizeof(label),"Random   %d",c.randomBest[id]);
        g.text(350,y+20,label,Font::Body,cyan);
    }
    center(g,CareerBack,202,"Scheduled shifts earn stars at 200, 450 and 650 points",Font::Body,soft);
    g.roundRect(CareerBack,9,cyan);
    center(g,CareerBack,246,"Back to shifts",Font::Title,navy);
}
} // namespace

void stars(Canvas& g,int x,int y,int earned) {
    for (int i=0;i<3;++i) star(g,x+i*20,y,i<earned?amber:rgb(0x47647b));
}

void drawMenu(Canvas& g,const Controls& ui) {
    g.rect({0,0,Width,Height},navy);
    if (ui.page==Page::About || ui.page==Page::Help) {
        drawAbout(g,ui.page);
        return;
    }
    if (ui.page==Page::Career) {
        career(g,ui);
        return;
    }
    skyline(g,ui.choice);
    g.text(43,20,"AIR TRAFFIC SIMULATOR",Font::Small,cyan);
    g.largeText(13,55,"Tower Control",2,white,-1);
    char status[38];
    g.roundRect(CareerHome,8,edge);
    g.roundRect({11,63,CareerHome.w-2,41},7,navy);
    g.text(19,80,"Career",Font::Bold,white);
    g.text(19,96,ui.storageOK?ui.career.rank():"Save unavailable",Font::Small,ui.storageOK?soft:amber);
    star(g,85,75,amber);
    snprintf(status,sizeof(status),"%d/12",ui.career.total());
    g.text(96,80,status,Font::Bold,white);
    g.roundRect(AboutHome,8,edge);
    g.roundRect({153,63,AboutHome.w-2,41},7,navy);
    g.circle(182,75,7,cyan,1.5f);
    g.dot(182,72,1,cyan);
    g.line(182,75,182,78,cyan,2);
    center(g,AboutHome,98,"About",Font::Bold,white);

    for (int i=0;i<2;++i) {
        const Box b=i?LakeTab:PortTab;
        const bool active=ui.choice/2==i;
        g.rect({b.x,109,b.w,40},active?slate:navy);
        center(g,b,135,i?"Lake Haven    /    12":"Port Alder    /    07",Font::Title,active?white:soft);
        if (active) g.rect({b.x+10,146,b.w-20,3},cyan);
    }
    shiftTile(g,DayButton,ui,ui.choice/2*2);
    shiftTile(g,NightButton,ui,ui.choice/2*2+1);
    auto item=[&](Box b,const char* title,const char* sub,bool primary=false) {
        g.roundRect(b,9,primary?cyan:slate);
        center(g,b,238,title,Font::Title,primary?navy:white);
        center(g,b,255,sub,Font::Small,primary?navy:soft);
    };
    item(LearnHome,"Learn","First shift");
    item(PracticeHome,"Practice","Free play + drills");
    item(RandomHome,"Random","New traffic");
    item(StartHome,"Start shift","3 min career",true);
}

void pauseMenu(Canvas& g,const Controls& ui) {
    const Shift& s=ui.shift;
    g.rect({0,0,Width,Height},navy);
    g.rect({16,17,5,18},cyan);
    g.rect({25,17,5,18},cyan);
    g.text(43,32,s.seed?"Random shift paused":"Shift paused",Font::Title,white);
    char status[56];
    snprintf(status,sizeof(status),"%u:%02u / 3:00",unsigned(s.ms/60000),unsigned(s.ms/1000%60));
    g.text(463-g.measure(status,Font::Title),32,status,Font::Title,cyan);
    snprintf(status,sizeof(status),"%s  /  %s      %d of 7 flights      %d points",
             airportName(s.scenario),shiftName(s.scenario),s.completed,s.score());
    g.text(16,59,status,Font::Body,soft);
    if (ui.pending!=Leave::None) {
        const char* action="";
        switch (ui.pending) {
            case Leave::Home: action="Go home"; break;
            case Leave::Restart: action="Restart"; break;
            case Leave::Practice: action="Start practice"; break;
            case Leave::Crossing: action="Start Crossing"; break;
            case Leave::Runway: action="Start Runway"; break;
            case Leave::Divert: action="Start Divert"; break;
            case Leave::Mayday: action="Start Mayday"; break;
            case Leave::None: break;
        }
        g.roundRect({14,79,452,101},9,slate);
        g.text(30,108,"Discard this shift?",Font::Title,amber);
        g.text(30,134,"Your current score and orders will be lost.",Font::Body,white);
        g.text(30,156,ui.pending==Leave::Restart?"Restart uses the same traffic.":"Your saved records will stay intact.",Font::Body,soft);
        menuButton(g,KeepShift,"Cancel",true);
        menuButton(g,DiscardShift,action);
        return;
    }
    menuButton(g,PauseHome,"Home");
    menuButton(g,PauseRestart,"Restart");
    menuButton(g,PausePractice,"Practice");
    menuButton(g,PauseCrossing,"Crossing");
    menuButton(g,PauseRunway,"Runway");
    menuButton(g,PauseDivert,"Divert");
    menuButton(g,PauseMayday,"Mayday");
    menuButton(g,PauseResume,"Resume shift",true);
}

void lessonPrompt(Canvas& g,int step) {
    if (step==5) {
        g.rect({0,0,Width,Height},navy);
        g.text(16,27,"FIRST SHIFT    /    4 OF 4",Font::Bold,cyan);
        g.text(16,60,"Seven flights, one runway",Font::Title,white);
        g.roundRect({14,77,452,112},9,slate);
        g.text(29,103,"Keep 16 seconds between runway entries.",Font::Bold,white);
        g.text(29,128,"At 1:15, clear the low-fuel arrival first.",Font::Body,soft);
        g.text(29,150,"Tap a plane or Next to select a waiting flight.",Font::Body,soft);
        g.text(29,172,"Use the top right menu to pause.",Font::Body,soft);
        menuButton(g,LessonHome,"Home");
        menuButton(g,LessonStart,"Play Port Alder day",true);
        return;
    }
    constexpr const char* title[]={"Launch WJA217","Clear ACA452","Clear JBU624","Queue POE348"};
    constexpr const char* tip[]={
        "Tap Take off. WJA217 needs 16 seconds on the runway.",
        "Tap Land now. ACA452 will touch down after WJA217 leaves.",
        "Tap Land to clear the next arrival for 1:02.",
        "Tap Queue. A launch now would force JBU624 to circle."
    };
    g.rect({0,0,Width,69},navy);
    g.text(12,23,title[step-1],Font::Title,white);
    char progress[36];
    snprintf(progress,sizeof(progress),"STEP %d / 4    TIME PAUSED",step);
    g.text(204,22,progress,Font::Small,cyan);
    g.roundRect({391,5,81,32},6,slate);
    center(g,LessonExit,26,"Exit",Font::Bold,white);
    g.text(12,53,tip[step-1],Font::Body,white);
    g.rect({0,66,Width,3},slate);
    g.rect({0,66,Width*step/4,3},cyan);
    const Box b=step==4?PlanButton:NowButton;
    // Hide commands that cannot be used during this guided decision.
    g.rect({124,MapBottom+2,Width-124,Height-MapBottom-2},navy);
    g.roundRect({b.x+2,b.y+4,b.w-4,44},7,cyan);
    center(g,b,251,step==1?"Take off":step==4?"Queue":"Land",Font::Title,navy);
}

void homeShortcut(Canvas& g,bool inShift) {
    g.rect(HomeButton,navy);
    g.roundRect({4,116,472,46},7,slate);
    for (int i=0;i<4;++i) g.roundRect({17+14*(i%2),127+14*(i/2),11,11},2,cyan);
    g.text(58,136,"Home",Font::Title,white);
    g.text(58,153,inShift?"Leave this shift without saving":"Airports, day and night shifts, career",Font::Body,soft);
    g.line(452,133,458,139,cyan,2);
    g.line(458,139,452,145,cyan,2);
}

void replayBar(Canvas& g,const Controls& ui) {
    const auto& rec=ui.recording;
    const auto& s=ui.shift;
    char line[48];
    if (rec.played) {
        const auto& e=rec.entries[rec.played-1];
        snprintf(line,sizeof(line),"%u:%02u   %s",unsigned(e.ms/60000),unsigned(e.ms/1000%60),s.booking(e.id).code);
        g.text(10,241,line,Font::Bold,cyan);
        g.text(10,260,e.order==Order::Land?"Land":e.order==Order::Queue?"Queue":
               e.order==Order::Takeoff?"Take off":"Hold",Font::Title,white);
    } else g.text(10,251,"No orders yet",Font::Bold,soft);
    auto button=[&](Box b,const char* name) {
        g.roundRect({b.x+3,b.y+5,b.w-6,42},7,slate);
        center(g,b,251,name,Font::Bold,white);
    };
    button(WatchPause,ui.paused?"Resume":"Pause");
    snprintf(line,sizeof(line),"%dx",ui.speed);
    button(WatchSpeed,line);
    button(WatchExit,"Report");
    g.rect({0,220,int((s.ms/1000)*Width/(ShiftMs/1000)),2},cyan);
}
} // namespace atc
