#if POCKET_OS_APP_RIDDIM
// Hosted repeating clip transport; not an independent realtime audio callback.
static riddim::Bank riddim_bank;
static riddim::Pattern& riddim_pattern(){return riddim_bank.active();}
static riddim::Synth riddim_synth;
static int16_t riddim_pcm[2][riddim::Synth::max_frames];
static unsigned riddim_buffer=0;
static bool riddim_mixer=false;
static bool riddim_instruments=false;
static bool riddim_song_view=false;
static bool riddim_song_playing=false;
static riddim::Song riddim_song;
// One immutable arrangement buffer while playing; edits require STOP.
static int16_t riddim_song_pcm[riddim::Song::max_frames];
static const char* const riddim_waves[]={"AUTO","TRI","SQR","SAW","NOISE"};
static bool riddim_looping=false;
static const char* riddim_status="EDIT PADS / PREVIEW ONE BAR";
static const char* const riddim_names[]={"KICK","CLAP","HAT","OPEN","BASS","LEAD","CHIP","FX"};
static int riddim_cell(PocketOSAppContext& c){return (int(c.width())-84)/16;}
static int riddim_row(PocketOSAppContext& c){return (int(c.height())-200)/8;}
static int riddim_tab_x(PocketOSAppContext& c){return int(c.width())-108;}
static int riddim_gain_width(PocketOSAppContext& c){return int(c.width())-208;}
static bool riddim_submit(PocketOSAppContext& c,bool loop){
    const unsigned next=1-riddim_buffer;
    const auto n=riddim::Synth::frames_for(riddim_pattern().bpm);
    if(!riddim_synth.render(riddim_pattern(),riddim_pcm[next],riddim::Synth::max_frames))return false;
    const bool ok=loop?c.loop_pcm(riddim_pcm[next],n,riddim::Synth::rate,1)
                      :c.play_pcm(riddim_pcm[next],n,riddim::Synth::rate,1);
    if(ok){riddim_buffer=next;riddim_looping=loop;riddim_song_playing=false;}
    return ok;
}
// The alternate app buffer is never the active borrowed clip. The backend
// copies queued edits synchronously, so repeated edits can reuse it safely.
static void riddim_edited(PocketOSAppContext& c,const char* idle_status){
    if(riddim_song_playing){riddim_status="SONG PLAYING / EDITS ON NEXT START";return;}
    if(!riddim_looping){riddim_status=idle_status;return;}
    const unsigned scratch=1-riddim_buffer;
    const auto n=riddim::Synth::frames_for(riddim_pattern().bpm);
    const bool ok=riddim_synth.render(riddim_pattern(),riddim_pcm[scratch],riddim::Synth::max_frames)
        && c.queue_pcm_loop(riddim_pcm[scratch],n,riddim::Synth::rate,1);
    riddim_status=ok?"EDIT QUEUED / NEXT BAR":"QUEUE FAILED / LOOP UNCHANGED";
}
static void riddim_exit(PocketOSAppContext& c){
    if(riddim_looping)c.stop_pcm_loop();
    riddim_looping=false;riddim_song_playing=false;riddim_status="EDIT PADS / PREVIEW ONE BAR";
}
static constexpr const char* riddim_file="apps/riddim.bank";
static bool riddim_save(PocketOSAppContext& c){
    uint8_t data[riddim::Bank::bytes];
    return riddim_bank.encode(data,sizeof data)&&c.write_file(riddim_file,data,sizeof data);
}
static bool riddim_load(PocketOSAppContext& c){
    uint8_t data[riddim::Bank::bytes];size_t n=0;
    return c.read_file(riddim_file,data,sizeof data,n)&&riddim_bank.decode(data,n);
}
static constexpr const char* riddim_song_file="apps/riddim.song";
static bool riddim_song_save(PocketOSAppContext& c){
    uint8_t data[riddim::Song::bytes];
    return riddim_song.encode(data,sizeof data)&&c.write_file(riddim_song_file,data,sizeof data);
}
static bool riddim_song_load(PocketOSAppContext& c){
    uint8_t data[riddim::Song::bytes];size_t n=0;
    return c.read_file(riddim_song_file,data,sizeof data,n)&&riddim_song.decode(data,n);
}
static bool riddim_play_song(PocketOSAppContext& c){
    if(riddim_song_playing)return false;
    const auto n=riddim_song.frames(riddim_bank);
    if(!riddim_song.render(riddim_bank,riddim_synth,riddim_song_pcm,riddim::Song::max_frames)
        || !c.loop_pcm(riddim_song_pcm,n,riddim::Synth::rate,1))return false;
    riddim_song_playing=true;riddim_looping=true;return true;
}
static void riddim_update(PocketOSAppContext& c){
    c.gui_page("RIDDIM","POCKET GROOVEBOX");
    const int cell=riddim_cell(c), row=riddim_row(c);
    if(cell<4 || row<8) return;
    char bpm[24];snprintf(bpm,sizeof(bpm),"%u BPM",riddim_pattern().bpm);
    c.gui_button(12,82,96,36,"PREVIEW");
    c.gui_button(116,82,44,36,"-");
    c.gui_button(168,82,44,36,"+");
    c.text(220,92,PocketOSTextSize::Small,c.theme_color(STD1),bpm);
    if(c.width()>=480)c.gui_button(300,82,64,36,riddim_looping?"STOP":"LOOP",false,riddim_looping);
    c.gui_button(riddim_tab_x(c),82,96,36,riddim_mixer?"PATTERN":"MIXER",false,riddim_mixer);
    c.gui_button(12,120,44,32,"<");
    char slot[16];snprintf(slot,sizeof slot,"P%02u",riddim_bank.selected+1);
    c.text(64,130,PocketOSTextSize::Small,c.theme_color(STD1),slot);
    c.gui_button(120,120,44,32,">");
    c.gui_button(176,120,76,32,"SAVE");
    c.gui_button(260,120,76,32,"LOAD");
    if(c.width()>=480)c.gui_button(348,120,100,32,riddim_instruments?"PATTERN":"SYNTH",false,riddim_instruments);
    if(c.width()>=600)c.gui_button(460,120,100,32,riddim_song_view?"PATTERN":"SONG",false,riddim_song_view);
    if(riddim_song_view){
        c.gui_button(12,164,92,36,riddim_song_playing?"STOP":"PLAY SONG",false,riddim_song_playing);
        c.gui_button(112,164,44,36,"-");
        char bars[20];snprintf(bars,sizeof bars,"%u BARS",unsigned(riddim_song.length));
        c.text(164,176,PocketOSTextSize::Small,c.theme_color(STD1),bars);
        c.gui_button(250,164,44,36,"+");
        c.gui_button(304,164,96,36,"SAVE SONG");
        c.gui_button(408,164,96,36,"LOAD SONG");
        const int sw=(int(c.width())-24)/4, sh=(int(c.height())-254)/4;
        if(sh<14)return;
        for(unsigned i=0;i<16;++i){
            char label[32];snprintf(label,sizeof label,"%02u / P%02u",i+1,unsigned(riddim_song.slots[i])+1);
            c.gui_button(12+int(i%4)*sw,208+int(i/4)*sh,sw-4,sh-4,label,false,i<riddim_song.length);
        }
        c.text(12,int(c.height())-40,PocketOSTextSize::Small,c.theme_color(STD0),riddim_status);
        return;
    }
    for(unsigned t=0;t<8;++t){
        const int y=156+int(t)*row;
        const uint16_t color=t<4?c.rgb565(238,75,64):t==4?c.rgb565(242,192,52):t<6?c.rgb565(58,205,110):c.rgb565(54,199,220);
        c.text(12,y+3,PocketOSTextSize::Small,color,riddim_names[t]);
        if(riddim_instruments){
            const int w=(int(c.width())-84)/3;
            char pitch[24],decay[24];
            snprintf(pitch,sizeof pitch,"PITCH %u%%",unsigned(riddim_pattern().pitch[t]));
            snprintf(decay,sizeof decay,"DECAY %u%%",unsigned(riddim_pattern().decay[t]));
            c.gui_button(74,y,w-4,row-3,pitch);
            c.gui_button(74+w,y,w-4,row-3,decay);
            c.gui_button(74+2*w,y,w-4,row-3,riddim_waves[riddim_pattern().wave[t]]);
            continue;
        }
        if(riddim_mixer){
            const int gain_width=riddim_gain_width(c);
            const int gx=74, gy=y+row/3, gh=row/3;
            c.fill_rect(gx,gy,gain_width,gh,2,c.theme_color(BG1));
            const int fill=gain_width*riddim_pattern().level[t]/100;
            if(fill>0)c.fill_rect(gx,gy,fill,gh,2,color);
            char level[8];snprintf(level,sizeof(level),"%u%%",unsigned(riddim_pattern().level[t]));
            c.text(gx, y+1, PocketOSTextSize::Small,c.theme_color(STD1),level);
            const int bx=int(c.width())-124;
            c.gui_button(bx,y,52,row-3,"M",false,(riddim_pattern().muted&(1u<<t))!=0);
            c.gui_button(bx+56,y,52,row-3,"S",false,(riddim_pattern().solo&(1u<<t))!=0);
            continue;
        }
        for(unsigned s=0;s<16;++s){
            const int x=74+int(s)*cell;
            const bool on=(riddim_pattern().pads[t]&(1u<<s))!=0;
            c.fill_rect(x,y,cell-2,row-3,2,on?color:c.theme_color(BG1));
            if(s%4==0) c.rect(x,y,cell-2,row-3,c.theme_color(STD0));
        }
    }
    c.text(12,156+8*row+5,PocketOSTextSize::Small,c.theme_color(STD0),riddim_status);
}
static bool riddim_event(PocketOSAppContext& c,const PocketOSEvent& e){
    const bool tap=e.type==PocketOSEventType::Tap;
    if(!tap && !(riddim_mixer && e.type==PocketOSEventType::Drag)) return false;
    const int cell=riddim_cell(c), row=riddim_row(c);
    if(cell<4 || row<8) return false;
    if(tap && e.y>=82 && e.y<118){
        if(e.x>=riddim_tab_x(c) && e.x<riddim_tab_x(c)+96){
            riddim_mixer=!riddim_mixer;riddim_instruments=false;riddim_song_view=false;c.invalidate();return true;
        }
        if(c.width()>=480 && e.x>=300 && e.x<364){
            if(riddim_looping){
                if(c.stop_pcm_loop()){riddim_looping=false;riddim_song_playing=false;riddim_status="LOOP STOPPED / QUEUE DRAINS";}
                else riddim_status="STOP UNAVAILABLE";
            }else if(riddim_submit(c,true))riddim_status="LOOP PLAYING / EDITS NEXT BAR";
            else riddim_status="LOOP UNAVAILABLE OR MUTED";
        }else if(e.x>=12 && e.x<108){
            if(riddim_submit(c,false))riddim_status="ONE BAR SUBMITTED";
            else riddim_status="AUDIO UNAVAILABLE OR MUTED";
        } else if(e.x>=116 && e.x<160 && riddim_pattern().bpm>60){
            --riddim_pattern().bpm;riddim_edited(c,"TEMPO EDIT / PREVIEW TO HEAR");
        }else if(e.x>=168 && e.x<212 && riddim_pattern().bpm<200){
            ++riddim_pattern().bpm;riddim_edited(c,"TEMPO EDIT / PREVIEW TO HEAR");
        }
        else return false;
        c.invalidate();return true;
    }
    if(tap && e.y>=120 && e.y<152){
        if(c.width()>=600 && e.x>=460 && e.x<560){
            riddim_song_view=!riddim_song_view;riddim_mixer=false;riddim_instruments=false;c.invalidate();return true;
        }
        if(c.width()>=480 && e.x>=348 && e.x<448){
            riddim_instruments=!riddim_instruments;riddim_mixer=false;riddim_song_view=false;c.invalidate();return true;
        }
        if(e.x>=12 && e.x<56){
            riddim_bank.selected=(riddim_bank.selected+15)%16;
            riddim_edited(c,"PATTERN SELECTED / PREVIEW TO HEAR");
        }else if(e.x>=120 && e.x<164){
            riddim_bank.selected=(riddim_bank.selected+1)%16;
            riddim_edited(c,"PATTERN SELECTED / PREVIEW TO HEAR");
        }else if(e.x>=176 && e.x<252){
            riddim_status=riddim_save(c)?"BANK SAVED":"BANK SAVE FAILED";
        }else if(e.x>=260 && e.x<336){
            if(riddim_load(c))riddim_edited(c,"BANK LOADED / PREVIEW TO HEAR");
            else riddim_status="BANK LOAD FAILED / EDITS KEPT";
        }else return false;
        c.invalidate();return true;
    }
    if(riddim_song_view){
        if(!tap)return false;
        if(e.y>=164 && e.y<200){
            if(e.x>=12 && e.x<104){
                if(riddim_song_playing){
                    if(c.stop_pcm_loop()){riddim_song_playing=false;riddim_looping=false;riddim_status="SONG STOPPED";}
                    else riddim_status="STOP UNAVAILABLE";
                }else riddim_status=riddim_play_song(c)?"SONG LOOP PLAYING":"SONG AUDIO UNAVAILABLE";
            }else if(e.x>=112 && e.x<156 && riddim_song.length>1)--riddim_song.length;
            else if(e.x>=250 && e.x<294 && riddim_song.length<16)++riddim_song.length;
            else if(e.x>=304 && e.x<400)riddim_status=riddim_song_save(c)?"SONG SAVED":"SONG SAVE FAILED";
            else if(e.x>=408 && e.x<504)riddim_status=riddim_song_load(c)?"SONG LOADED / NEXT START":"SONG LOAD FAILED / EDITS KEPT";
            else return false;
            c.invalidate();return true;
        }
        const int sw=(int(c.width())-24)/4,sh=(int(c.height())-254)/4;
        if(sh>=14 && e.x>=12 && e.x<12+4*sw && e.y>=208 && e.y<208+4*sh){
            const unsigned i=unsigned((e.y-208)/sh)*4+unsigned((e.x-12)/sw);
            riddim_song.slots[i]=uint8_t((riddim_song.slots[i]+1)%16);
            riddim_status="SONG EDIT / NEXT START";c.invalidate();return true;
        }
        return false;
    }
    if(tap && riddim_instruments && e.y>=156 && e.y<156+8*row){
        const unsigned t=unsigned((e.y-156)/row);
        const int w=(int(c.width())-84)/3;
        if(e.x<74 || e.x>=74+3*w)return false;
        const int column=(e.x-74)/w;
        auto& p=riddim_pattern();
        if(column==0)p.pitch[t]=uint8_t(p.pitch[t]>=200?50:p.pitch[t]+25);
        else if(column==1)p.decay[t]=uint8_t(p.decay[t]>=200?25:p.decay[t]+25);
        else p.wave[t]=uint8_t((p.wave[t]+1)%5);
        riddim_edited(c,"SYNTH EDIT / PREVIEW TO HEAR");c.invalidate();return true;
    }
    if(riddim_mixer && e.y>=156 && e.y<156+8*row){
        const unsigned t=unsigned((e.y-156)/row);
        const int gx=74, gw=riddim_gain_width(c), bx=int(c.width())-124;
        if(e.x>=gx && e.x<gx+gw){
            riddim_pattern().level[t]=uint8_t((e.x-gx)*100/(gw-1));
        }else if(tap && e.x>=bx && e.x<bx+52){
            riddim_pattern().muted^=uint8_t(1u<<t);
        }else if(tap && e.x>=bx+56 && e.x<bx+108){
            riddim_pattern().solo^=uint8_t(1u<<t);
        }else return false;
        riddim_edited(c,"MIXER EDIT / PREVIEW TO HEAR");c.invalidate();return true;
    }
    if(tap && !riddim_mixer && !riddim_instruments && e.x>=74 && e.x<74+16*cell && e.y>=156 && e.y<156+8*row){
        const unsigned t=unsigned((e.y-156)/row),s=unsigned((e.x-74)/cell);
        riddim_pattern().pads[t]^=uint16_t(1u<<s);
        riddim_edited(c,"PATTERN EDIT / PREVIEW TO HEAR");c.invalidate();return true;
    }
    return false;
}
#endif
