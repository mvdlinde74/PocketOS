#if POCKET_OS_APP_RIDDIM
// Windows-only first beat preview; no continuous transport claim.
static riddim::Pattern riddim_pattern;
static riddim::Synth riddim_synth;
static int16_t riddim_pcm[2][riddim::Synth::max_frames];
static unsigned riddim_buffer=0;
static const char* riddim_status="EDIT PADS / PREVIEW ONE BAR";
static const char* const riddim_names[]={"KICK","CLAP","HAT","OPEN","BASS","LEAD","CHIP","FX"};
static int riddim_cell(PocketOSAppContext& c){return (int(c.width())-84)/16;}
static int riddim_row(PocketOSAppContext& c){return (int(c.height())-170)/8;}
static void riddim_update(PocketOSAppContext& c){
    c.gui_page("RIDDIM","POCKET GROOVEBOX");
    const int cell=riddim_cell(c), row=riddim_row(c);
    if(cell<4 || row<8) return;
    char bpm[24];snprintf(bpm,sizeof(bpm),"%u BPM",riddim_pattern.bpm);
    c.gui_button(12,82,96,36,"PREVIEW");
    c.gui_button(116,82,44,36,"-");
    c.gui_button(168,82,44,36,"+");
    c.text(220,92,PocketOSTextSize::Small,c.theme_color(STD1),bpm);
    for(unsigned t=0;t<8;++t){
        const int y=128+int(t)*row;
        const uint16_t color=t<4?c.rgb565(238,75,64):t==4?c.rgb565(242,192,52):t<6?c.rgb565(58,205,110):c.rgb565(54,199,220);
        c.text(12,y+3,PocketOSTextSize::Small,color,riddim_names[t]);
        for(unsigned s=0;s<16;++s){
            const int x=74+int(s)*cell;
            const bool on=(riddim_pattern.pads[t]&(1u<<s))!=0;
            c.fill_rect(x,y,cell-2,row-3,2,on?color:c.theme_color(BG1));
            if(s%4==0) c.rect(x,y,cell-2,row-3,c.theme_color(STD0));
        }
    }
    c.text(12,128+8*row+5,PocketOSTextSize::Small,c.theme_color(STD0),riddim_status);
}
static bool riddim_event(PocketOSAppContext& c,const PocketOSEvent& e){
    if(e.type!=PocketOSEventType::Tap) return false;
    const int cell=riddim_cell(c), row=riddim_row(c);
    if(cell<4 || row<8) return false;
    if(e.y>=82 && e.y<118){
        if(e.x>=12 && e.x<108){
            const unsigned next=1-riddim_buffer;
            const auto n=riddim::Synth::frames_for(riddim_pattern.bpm);
            if(riddim_synth.render(riddim_pattern,riddim_pcm[next],riddim::Synth::max_frames)
                && c.play_pcm(riddim_pcm[next],n,riddim::Synth::rate,1)){
                riddim_buffer=next;riddim_status="ONE BAR SUBMITTED";
            } else riddim_status="AUDIO UNAVAILABLE OR MUTED";
        } else if(e.x>=116 && e.x<160 && riddim_pattern.bpm>60) --riddim_pattern.bpm;
        else if(e.x>=168 && e.x<212 && riddim_pattern.bpm<200) ++riddim_pattern.bpm;
        else return false;
        c.invalidate();return true;
    }
    if(e.x>=74 && e.x<74+16*cell && e.y>=128 && e.y<128+8*row){
        const unsigned t=unsigned((e.y-128)/row),s=unsigned((e.x-74)/cell);
        riddim_pattern.pads[t]^=uint16_t(1u<<s);
        c.invalidate();return true;
    }
    return false;
}
#endif
