// Included by riddim.cpp inside the app namespace. UI owns a SongStore;
// widgets never modify an audio runtime directly.
namespace riddim_workspace {
using namespace riddim::v2;
using namespace pocketos;
enum Screen { Tracker, SynthScreen, BankScreen, SampleScreen, Keyboard, Mixer, Arrangement, Project };
enum Action { Back=1, Play, Audition, BpmDown, BpmUp, AddSynth, AddBank, AddSample, Edit, Keys,
              MixView, OrderView, ProjectView, Previous, Next, NewPattern, Apply, Erase, Rest,
              OctDown, OctUp, Mute, Solo, MasterDown, MasterUp, Load, Mode, Builtin, OrderAdd,
              OrderRemove, OrderUp, OrderDown, RepeatDown, RepeatUp, WaveBase=100, BankBase=120 };
struct Button { PocketGUIRect r; int action; };
struct Workspace {
    SongStore song;
    PreviewRenderer renderer;
    PreviewReport report{};
    SynthRuntime audition_synth;
    SampleRuntime audition_sample;
    int16_t pcm[PreviewRenderer::max_frames*2]{};
    int16_t kick[7680]{}, imported[32768]{};
    uint8_t wav[66048]{};
    SampleId kick_id{},import_id{};
    PcmAsset import_asset{};
    PatternId pattern_id{};
    unsigned pattern_index=0,order_index=0,octave=4;
    Screen screen=Tracker;
    Instrument draft{};
    PocketGUIDataGrid grid,order_grid;
    PocketGUIPianoKeyboard keyboard;
    PocketGUIWaveformView waveform;
    PocketGUIKnob knobs[6];
    PocketGUILevelMeter meter;
    WaveformPeak bins[128]{};
    char knob_text[6][24]{};
    Button buttons[40]{};
    unsigned button_count=0,knob_count=0;
    bool playing=false,auditioning=false,has_report=false;
    const char* status="SELECT A CELL OR ADD A CHANNEL";
    unsigned width=800,height=480;
    Workspace(){
        grid.set_source(gridText,gridAction,this);grid.set_style(gridStyle);grid.set_focused(true);
        order_grid.set_source(orderText,orderAction,this);order_grid.set_focused(true);
        keyboard.set_callback(note,this);keyboard.set_focused(true);keyboard.set_range(60,84);
        waveform.set_callback(trim,this);
        meter.configure({},2);meter.set_orientation(PocketGUIOrientation::Horizontal);
        meter.set_labels("-96 dB","0 dB");meter.set_segmented(true);
        Sample s{};s.name.assign("Kick.wav");s.asset.assign("builtin:kick");
        s.frames=7680;s.sample_rate=16000;s.channels=1;song.addSample(s,kick_id);
        float phase=0;
        for(unsigned n=0;n<7680;++n){
            const float t=float(n)/16000;phase+=6.2831853f*(48+105*expf(-t*48))/16000;
            kick[n]=int16_t(26000*sinf(phase)*expf(-t*15));
        }
        Instrument i{};i.name.assign("BASS");i.synth={Waveform::Saw,550,350,{2,130,600,90}};add(i);
        i={};i.name.assign("KEYS");i.type=InstrumentType::Bank;i.bank.bank.assign(local_bank_key);add(i);
        i={};i.name.assign("KICK");i.type=InstrumentType::Sample;i.sample.sample=kick_id;i.sample.end_frame=7680;add(i);
        Pattern p{};p.name.assign("P01");song.addPattern(p,pattern_id);song.insertOrder(0,{pattern_id,1});
        for(unsigned row=0;row<16;row+=4){
            seed(row,0,36);seed(row,1,row%8?67:60);seed(row,2,60);
        }
        grid.model().dimensions(16,3);grid.model().select({0,0});
    }
    void seed(unsigned row,unsigned col,uint8_t pitch){
        Channel c{};if(song.channelAt(col,c)==Result::Ok)
            song.putEvent(pattern_id,{c.id,row*ticks_per_step,EventType::Note,pitch,100,ticks_per_step});
    }
    Result add(const Instrument& i){
        if(song.channelCount()>=song.limits().channels)return Result::Capacity;
        InstrumentId id{};auto r=song.addInstrument(i,id);if(r!=Result::Ok)return r;
        Channel c{};c.name=i.name;c.instrument=id;c.mix.gain_centidb=-1000;ChannelId cid{};
        r=song.addChannel(c,cid);if(r!=Result::Ok)song.removeInstrument(id);return r;
    }
    Channel channel()const{Channel c{};song.channelAt(grid.model().selection().column,c);return c;}
    Pattern pattern()const{Pattern p{};findPattern(song,pattern_id,p);return p;}
    static bool resolve(void* user,SampleId id,PcmAsset& a){
        auto& self=*static_cast<Workspace*>(user);
        if(id==self.kick_id){a={self.kick,7680,16000,1};return true;}
        if(id&&id==self.import_id){a=self.import_asset;return true;}return false;
    }
    static void gridText(void* user,DataGridLabel kind,DataGridCell cell,char* text,size_t n){
        auto& self=*static_cast<Workspace*>(user);
        if(kind==DataGridLabel::RowHeader){snprintf(text,n,"%02u",unsigned(cell.row));return;}
        Channel ch{};if(self.song.channelAt(cell.column,ch)!=Result::Ok)return;
        if(kind==DataGridLabel::ColumnHeader){snprintf(text,n,"%s",ch.name.value);return;}
        size_t count=0;self.song.eventCount(self.pattern_id,count);
        for(size_t j=0;j<count;++j){Event e{};self.song.eventAt(self.pattern_id,j,e);
            if(e.channel==ch.id&&e.tick==cell.row*ticks_per_step){
                if(e.type==EventType::Release){snprintf(text,n,"OFF");return;}
                static const char* notes[]={"C-","C#","D-","D#","E-","F-","F#","G-","G#","A-","A#","B-"};
                snprintf(text,n,"%s%d",notes[e.pitch%12],int(e.pitch/12)-1);return;
            }
        }
        snprintf(text,n,"---");
    }
    static DataGridStyle gridStyle(void* user,DataGridLabel kind,DataGridCell cell){
        auto& self=*static_cast<Workspace*>(user);Channel c{};Instrument i{};
        if(kind==DataGridLabel::ColumnHeader&&self.song.channelAt(cell.column,c)==Result::Ok&&
            findInstrument(self.song,c.instrument,i)==Result::Ok)
            return {true,true,uint16_t(i.type==InstrumentType::Synth?0xf9aa:i.type==InstrumentType::Bank?0xff23:0x9f16),0x18e3};
        return {};
    }
    static void gridAction(void* user,DataGridAction a,DataGridCell){
        auto& self=*static_cast<Workspace*>(user);
        if(a==DataGridAction::Activate&&!self.playing)self.screen=Keyboard;
    }
    static void orderText(void* user,DataGridLabel kind,DataGridCell cell,char* text,size_t n){
        auto& self=*static_cast<Workspace*>(user);
        if(kind==DataGridLabel::RowHeader){snprintf(text,n,"%02u",unsigned(cell.row+1));return;}
        if(kind==DataGridLabel::ColumnHeader){snprintf(text,n,"%s",cell.column?"REPEATS":"PATTERN");return;}
        OrderEntry o{};Pattern p{};if(self.song.orderAt(cell.row,o)!=Result::Ok)return;
        if(cell.column)snprintf(text,n,"%u",unsigned(o.repeats));
        else if(findPattern(self.song,o.pattern,p)==Result::Ok)snprintf(text,n,"%s",p.name.value);
    }
    static void orderAction(void* user,DataGridAction,DataGridCell cell){static_cast<Workspace*>(user)->order_index=cell.row;}
    static void note(void* user,uint32_t,uint8_t pitch,bool pressed){
        auto& self=*static_cast<Workspace*>(user);if(!pressed||self.playing)return;
        auto pos=self.grid.model().selection();auto c=self.channel();
        if(!c.id||!self.grid.model().valid(pos))return;
        auto r=self.song.putEvent(self.pattern_id,{c.id,pos.row*ticks_per_step,EventType::Note,pitch,100,ticks_per_step});
        self.status=r==Result::Ok?"NOTE ENTERED":"NOTE CAPACITY REACHED";
        if(r==Result::Ok)self.grid.model().move(1,0);
    }
    static void trim(void* user,WaveformRange r){
        auto& self=*static_cast<Workspace*>(user);self.draft.sample.start_frame=r.start;self.draft.sample.end_frame=r.end;
    }
    void selectSample(SampleId id){
        PcmAsset a{};if(!resolve(this,id,a))return;
        draft.sample.sample=id;draft.sample.start_frame=0;draft.sample.end_frame=a.frames;
        Sample s{};if(findSample(song,id,s)==Result::Ok)draft.name=s.name;
        refreshWave();
    }
    void refreshWave(){
        PcmAsset a{};if(!resolve(this,draft.sample.sample,a)){waveform.clear();return;}
        const unsigned n=a.frames<128?a.frames:128;
        for(unsigned b=0;b<n;++b){
            int16_t lo=32767,hi=-32768;
            for(unsigned f=unsigned(uint64_t(b)*a.frames/n);f<unsigned(uint64_t(b+1)*a.frames/n);++f)
                for(unsigned ch=0;ch<a.channels;++ch){auto v=a.samples[f*a.channels+ch];if(v<lo)lo=v;if(v>hi)hi=v;}
            bins[b]={lo,hi};
        }
        waveform.set_data(bins,n,a.frames,a.rate);waveform.set_trim({draft.sample.start_frame,draft.sample.end_frame});
    }
    void load(PocketOSAppContext& c){
        if(import_id){selectSample(import_id);status="IMPORTED WAV SELECTED";return;}
        size_t bytes=0;WavInfo info{};
        if(!c.read_file("apps/riddim-sample.wav",wav,sizeof wav,bytes)||bytes>sizeof wav||decodeWav(wav,bytes,imported,32768,info)!=Result::Ok){
            status="WAV UNAVAILABLE / PCM16 MONO OR STEREO, MAX 32768 SAMPLES";return;
        }
        Sample s{};s.name.assign("Imported.wav");s.asset.assign("apps/riddim-sample.wav");
        s.frames=info.frames;s.sample_rate=info.rate;s.channels=info.channels;
        if(song.addSample(s,import_id)!=Result::Ok){status="SAMPLE CAPACITY REACHED";return;}
        import_asset={imported,info.frames,info.rate,info.channels};selectSample(import_id);status="WAV IMPORTED";
    }
    bool stop(PocketOSAppContext& c){
        if(playing&&!c.stop_pcm_loop()){status="STOP UNAVAILABLE";return false;}
        playing=auditioning=false;return true;
    }
    void play(PocketOSAppContext& c,bool arrangement){
        if(playing){if(stop(c))status="STOPPED";return;}
        auto r=renderer.render(song,pattern_id,arrangement,!arrangement,pcm,PreviewRenderer::max_frames,report,resolve,this);
        if(r!=Result::Ok){status=r==Result::Capacity?"PREVIEW LIMIT: 4 SECONDS":"PREVIEW RENDER FAILED";return;}
        has_report=true;
        playing=c.loop_pcm(pcm,report.frames,PreviewRenderer::rate,2);
        status=playing?(arrangement?"ARRANGEMENT CLIP LOOP":"PATTERN LOOP / STOP TO EDIT"):"AUDIO UNAVAILABLE";
    }
    void audition(PocketOSAppContext& c){
        if(playing){if(stop(c))status="AUDITION STOPPED";return;}
        InstrumentRuntime* rt=nullptr;
        if(draft.type==InstrumentType::Sample){
            Sample s{};PcmAsset a{};
            if(findSample(song,draft.sample.sample,s)!=Result::Ok||!resolve(this,s.id,a))return;
            audition_sample.panic(0);
            if(audition_sample.prepare({16000},draft.sample,s,a,1)!=Result::Ok)return;
            rt=&audition_sample;
        }else{
            SynthPatch p=draft.synth;if(draft.type==InstrumentType::Bank&&!bankPreset(draft.bank,p))return;
            audition_synth.panic(0);if(audition_synth.prepare({16000},p,1)!=Result::Ok)return;rt=&audition_synth;
        }
        if(rt->noteOn({1},60,90,0)!=Result::Ok)return;
        for(unsigned f=0;f<16000;++f){
            if(f==8000)rt->noteOff({1},f);
            StereoFrame v{};rt->render(&v,1);
            const auto clip=[](int32_t x){return int16_t(x/32768>32767?32767:x/32768<-32768?-32768:x/32768);};
            pcm[f*2]=clip(v.left);pcm[f*2+1]=clip(v.right);
        }
        rt->panic(16000);playing=c.loop_pcm(pcm,16000,16000,2);auditioning=playing;
        status=playing?"AUDITION LOOP / TAP STOP":"AUDIO UNAVAILABLE";
    }
    void editor(InstrumentType type,bool existing){
        draft={};
        if(existing){auto c=channel();if(findInstrument(song,c.instrument,draft)!=Result::Ok)return;type=draft.type;}
        else{draft.type=type;
            if(type==InstrumentType::Synth)draft.name.assign("SYNTH");
            if(type==InstrumentType::Bank){draft.name.assign(preset_names[0]);draft.bank.bank.assign(local_bank_key);}
            if(type==InstrumentType::Sample)selectSample(kick_id);
        }
        screen=type==InstrumentType::Synth?SynthScreen:type==InstrumentType::Bank?BankScreen:SampleScreen;
        if(screen==SampleScreen)refreshWave();
        status="AUDITION OR APPLY";
    }
    PocketGUIRect rect(int x,int y,int w,int h)const{return {int(x*width/800),int(y*height/480),int(w*width/800),int(h*height/480)};}
    void label(PocketOSAppContext& c,int x,int y,int w,int h,const char* s,uint16_t ink=0x18e3){
        auto r=rect(x,y,w,h);riddim_label(c,r.x,r.y,r.w,r.h,s,ink);
    }
    void panel(PocketOSAppContext& c,int x,int y,int w,int h){auto r=rect(x,y,w,h);c.fill_rect(r.x,r.y,r.w,r.h,8,0xe75d);}
    void button(PocketOSAppContext& c,int x,int y,int w,int h,const char* s,int a,uint16_t color=0xe75d,uint16_t ink=0x18e3){
        auto r=rect(x,y,w,h);c.fill_rect(r.x,r.y,r.w,r.h,7,color);riddim_label(c,r.x,r.y,r.w,r.h,s,ink);
        if(a&&button_count<40)buttons[button_count++]={r,a};
    }
    void knob(PocketOSAppContext& c,unsigned i,int x,int y,int w,int h,const char* name,float value,const char* fmt,int display){
        auto& k=knobs[i];k.set_bounds(rect(x,y,w,h));k.set_value(value);
        snprintf(knob_text[i],sizeof knob_text[i],fmt,display);k.set_label(name,knob_text[i]);k.render(c);
        if(knob_count<=i)knob_count=i+1;
    }
    void render(PocketOSAppContext& c){
        width=c.width();height=c.height();button_count=knob_count=0;c.clear(0xffff);
        static const char* titles[]={"RIDDIM V2","SYNTH V1","INSTRUMENT BANK","SAMPLER V1","KEYBOARD ENTRY","MIXER","SONG ARRANGEMENT","PROJECT"};
        button(c,8,8,88,36,screen==Tracker?"V1":"< TRACKER",Back);
        label(c,100,8,400,36,titles[screen],0x047f);
        if(screen==SynthScreen||screen==BankScreen||screen==SampleScreen)
            button(c,648,8,144,36,playing?"STOP":"AUDITION LOOP",Audition,0x047f,0xffff);
        else if(screen==Tracker||screen==Mixer||screen==Arrangement)
            button(c,648,8,144,36,playing?"STOP":"PLAY LOOP",Play,0x047f,0xffff);
        if(screen==Tracker){
            button(c,8,52,124,62,"PROJECT",ProjectView);
            button(c,140,52,152,62,"~  SYNTH",AddSynth,0xe985,0xffff);
            button(c,300,52,152,62,"INSTRUMENT",AddBank,0xfea0);
            button(c,460,52,152,62,"||| SAMPLE",AddSample,0x1d27,0xffff);
            char b[20];snprintf(b,sizeof b,"%u BPM",song.bpm());
            button(c,620,52,40,62,"-",BpmDown);label(c,662,52,86,62,b);button(c,750,52,42,62,"+",BpmUp);
            grid.set_bounds(rect(8,124,784,266));grid.set_geometry(int(124*width/800),int(24*height/480),int(42*width/800),int(30*height/480));
            if(grid.model().rows()!=pattern().steps||grid.model().columns()!=song.channelCount())
                grid.model().dimensions(pattern().steps,uint32_t(song.channelCount()));
            grid.render(c);
            button(c,8,400,52,38,"<",Previous);label(c,62,400,64,38,pattern().name.value);button(c,128,400,52,38,">",Next);
            button(c,188,400,60,38,"NEW",NewPattern);button(c,256,400,80,38,"EDIT",Edit);
            button(c,344,400,88,38,"MIXER",MixView);button(c,440,400,88,38,"SONG",OrderView);
            button(c,536,400,256,38,"KEYBOARD ENTRY",Keys,0x047f,0xffff);
        }else if(screen==SynthScreen){
            panel(c,8,52,784,76);label(c,10,52,126,76,"OSCILLATOR");
            static const char* names[]={"SINE","TRI","SAW","SQUARE","NOISE"};
            for(unsigned j=0;j<5;++j)button(c,140+j*128,60,120,60,names[j],WaveBase+j,j==unsigned(draft.synth.waveform)?0x047f:0xffff,j==unsigned(draft.synth.waveform)?0xffff:0x18e3);
            auto& p=draft.synth;panel(c,8,136,784,126);label(c,12,136,140,126,"LOW PASS FILTER");
            knob(c,0,144,140,150,118,"CUTOFF",logf(p.cutoff_hz/20.f)/logf(1000.f),"%d Hz",p.cutoff_hz);
            knob(c,1,300,140,150,118,"RESONANCE",p.resonance_permille/1000.f,"%d /1000",p.resonance_permille);
            // Real response of the audition DSP at its preview sample rate.
            auto plot=rect(466,150,308,90);c.fill_rect(plot.x,plot.y,plot.w,plot.h,5,0xffff);
            int last=plot.y+plot.h/2;
            for(int x=0;x<plot.w;++x){
                const float f=20*powf(400.f,float(x)/float(plot.w-1));
                const float db=20*log10f(SynthRuntime::response(p,f,16000));
                const int y=plot.y+riddim_clamp(int((12-db)/60*(plot.h-1)),0,plot.h-1);
                if(x)c.line(plot.x+x-1,last,plot.x+x,y,0x047f);
                last=y;
            }
            label(c,466,240,308,18,"20 Hz - 8 kHz");
            panel(c,8,270,784,128);label(c,10,270,104,24,"ADSR");
            auto env=rect(12,302,100,80);
            const auto& a=p.envelope;const unsigned sum=unsigned(a.attack_ms)+a.decay_ms+a.release_ms+250;
            const int x0=env.x,x1=x0+int(uint64_t(a.attack_ms)*(env.w-1)/sum);
            const int x2=x1+int(uint64_t(a.decay_ms)*(env.w-1)/sum);
            const int x3=x2+int(uint64_t(250)*(env.w-1)/sum),x4=env.x+env.w-1;
            const int y0=env.y+env.h-1,y1=env.y,y2=y0-int(uint64_t(a.sustain_permille)*(env.h-1)/1000);
            c.line(x0,y0,x1,y1,0x047f);c.line(x1,y1,x2,y2,0x047f);c.line(x2,y2,x3,y2,0x047f);c.line(x3,y2,x4,y0,0x047f);
            knob(c,2,116,274,154,120,"ATTACK",p.envelope.attack_ms/5000.f,"%d ms",p.envelope.attack_ms);
            knob(c,3,278,274,154,120,"DECAY",p.envelope.decay_ms/5000.f,"%d ms",p.envelope.decay_ms);
            knob(c,4,440,274,154,120,"SUSTAIN",p.envelope.sustain_permille/1000.f,"%d /1000",p.envelope.sustain_permille);
            knob(c,5,602,274,154,120,"RELEASE",p.envelope.release_ms/5000.f,"%d ms",p.envelope.release_ms);
            button(c,8,406,784,34,"APPLY",Apply,0x047f,0xffff);
        }else if(screen==BankScreen){
            label(c,8,52,784,35,"INTERNAL SYNTH PRESETS (NOT GENERAL MIDI)");
            for(unsigned j=0;j<preset_count;++j)button(c,8+(j%2)*396,94+(j/2)*73,388,65,preset_names[j],BankBase+j,j==draft.bank.program?0x047f:0xe75d,j==draft.bank.program?0xffff:0x18e3);
            button(c,8,406,784,34,"SELECT",Apply,0x047f,0xffff);
        }else if(screen==SampleScreen){
            panel(c,8,52,784,48);label(c,12,52,264,48,draft.name.value);
            button(c,280,56,144,40,"BUILT-IN KICK",Builtin,0xffff);button(c,432,56,184,40,"LOAD WAV",Load,0xffff);button(c,624,56,164,40,"REC N/A",0);
            waveform.set_bounds(rect(8,108,784,148));waveform.render(c);
            button(c,8,264,784,34,draft.sample.mode==SampleMode::Loop?"MODE: LOOP":"MODE: ONE SHOT",Mode);
            auto& p=draft.sample;panel(c,8,306,784,94);
            knob(c,0,28,308,224,90,"PITCH",(p.pitch_semitones+24)/48.f,"%d st",p.pitch_semitones);
            knob(c,1,288,308,224,90,"GAIN",(p.gain_centidb+9600)/10800.f,"%d cdb",p.gain_centidb);
            knob(c,2,548,308,224,90,"RELEASE",p.release_ms/5000.f,"%d ms",p.release_ms);
            button(c,8,406,784,34,"SELECT",Apply,0x047f,0xffff);
        }else if(screen==Keyboard){
            auto pos=grid.model().selection();char b[80];snprintf(b,sizeof b,"%s  /  STEP %02u",channel().name.value,unsigned(pos.row));
            label(c,8,52,784,48,b);keyboard.set_bounds(rect(8,110,784,254));keyboard.render(c);
            button(c,8,378,144,60,"OCTAVE -",OctDown);button(c,160,378,144,60,"OCTAVE +",OctUp);
            button(c,312,378,152,60,"REST / NEXT",Rest);button(c,472,378,152,60,"CLEAR CELL",Erase);button(c,632,378,160,60,"DONE",Back,0x047f,0xffff);
        }else if(screen==Mixer){
            auto ch=channel();button(c,8,56,120,42,"< CHANNEL",Previous);label(c,136,56,528,42,ch.name.value);button(c,672,56,120,42,"CHANNEL >",Next);
            panel(c,8,108,784,164);knob(c,0,50,112,300,150,"GAIN",(ch.mix.gain_centidb+9600)/10800.f,"%d cdb",ch.mix.gain_centidb);
            knob(c,1,450,112,300,150,"PAN",(ch.mix.pan_permille+1000)/2000.f,"%d /1000",ch.mix.pan_permille);
            button(c,8,280,180,42,ch.mix.mute?"MUTED":"MUTE",Mute,ch.mix.mute?0xf9aa:0xe75d);
            button(c,196,280,180,42,ch.mix.solo?"SOLO ON":"SOLO",Solo,ch.mix.solo?0xfea0:0xe75d);
            button(c,384,280,180,42,"MASTER -1 dB",MasterDown);button(c,572,280,220,42,"MASTER +1 dB",MasterUp);
            char m[80];snprintf(m,sizeof m,"MASTER %d cdb / LAST RENDER PEAK (NOT LIVE)",song.master().gain_centidb);label(c,8,326,784,30,m);
            meter.set_bounds(rect(8,360,784,76));
            auto col=grid.model().selection().column;
            if(has_report&&col<song.channelCount()&&report.channels[col].available){
                auto l=report.channels[col];meter.update(0,l.peak_left_centidbfs,l.clipped,c.millis());meter.update(1,l.peak_right_centidbfs,l.clipped,c.millis());
            }else{meter.unavailable(0);meter.unavailable(1);}meter.render(c);
        }else if(screen==Arrangement){
            label(c,8,50,784,36,pattern().name.value);
            order_grid.set_bounds(rect(8,90,784,250));order_grid.set_geometry(int(350*width/800),int(28*height/480),int(50*width/800),int(32*height/480));
            if(order_grid.model().rows()!=song.orderCount()||order_grid.model().columns()!=2)order_grid.model().dimensions(uint32_t(song.orderCount()),2);
            if(song.orderCount() && order_grid.model().selection().row!=order_index)order_grid.model().select({order_index,0});
            order_grid.render(c);
            button(c,8,352,120,40,"ADD PATTERN",OrderAdd);button(c,136,352,112,40,"REMOVE",OrderRemove);
            button(c,256,352,104,40,"MOVE UP",OrderUp);button(c,368,352,104,40,"MOVE DOWN",OrderDown);
            button(c,480,352,152,40,"REPEATS -",RepeatDown);button(c,640,352,152,40,"REPEATS +",RepeatUp);
            label(c,8,398,784,40,"SELECT PATTERN IN TRACKER; ARRANGEMENT PREVIEW MAX 4s");
        }else{
            label(c,8,90,784,80,song.name().value);label(c,8,180,784,60,"SESSION IN MEMORY / SAVE AND SHARE NOT IMPLEMENTED");
        }
        label(c,8,448,784,24,status);
    }
    void changeKnob(unsigned j,float v){
        if(screen==SynthScreen){auto& p=draft.synth;
            switch(j){case 0:p.cutoff_hz=uint16_t(riddim_clamp(int(20*powf(1000.f,v)+0.5f),20,20000));break;case 1:p.resonance_permille=uint16_t(v*1000);break;
            case 2:p.envelope.attack_ms=uint16_t(v*5000);break;case 3:p.envelope.decay_ms=uint16_t(v*5000);break;
            case 4:p.envelope.sustain_permille=uint16_t(v*1000);break;case 5:p.envelope.release_ms=uint16_t(v*5000);break;}
        }else if(screen==SampleScreen){auto& p=draft.sample;
            if(j==0)p.pitch_semitones=int8_t(-24+v*48);
            if(j==1)p.gain_centidb=int16_t(-9600+v*10800);
            if(j==2)p.release_ms=uint16_t(v*5000);
        }else if(screen==Mixer){auto ch=channel();if(j==0)ch.mix.gain_centidb=int16_t(-9600+v*10800);if(j==1)ch.mix.pan_permille=int16_t(-1000+v*2000);song.updateChannel(ch);has_report=false;}
    }
    void action(PocketOSAppContext& c,int a){
        if(a==Play){play(c,screen==Arrangement);return;}
        if(a==Audition){audition(c);return;}
        if(playing){status="STOP TO EDIT OR LEAVE";return;}
        if(a==Back){keyboard.cancel();waveform.cancel();for(auto& k:knobs)k.cancel();grid.set_focused(true);screen=Tracker;return;}
        if(a>=WaveBase&&a<WaveBase+5){draft.synth.waveform=Waveform(a-WaveBase);return;}
        if(a>=BankBase&&a<BankBase+int(preset_count)){draft.bank.program=uint8_t(a-BankBase);draft.name.assign(preset_names[draft.bank.program]);return;}
        switch(a){
        case AddSynth:editor(InstrumentType::Synth,false);break;
        case AddBank:editor(InstrumentType::Bank,false);break;
        case AddSample:editor(InstrumentType::Sample,false);break;
        case Edit:editor(InstrumentType::Synth,true);break;
        case Apply:{
            const auto r=draft.id?song.updateInstrument(draft):add(draft);
            if(r==Result::Ok){grid.model().dimensions(pattern().steps,uint32_t(song.channelCount()));
                if(!draft.id)grid.model().select({0,uint32_t(song.channelCount()-1)});
                screen=Tracker;status="INSTRUMENT APPLIED";has_report=false;
            }else status="INSTRUMENT INVALID OR CAPACITY REACHED";
            break;}
        case BpmDown:case BpmUp:song.setBpm(uint16_t(riddim_clamp(int(song.bpm())+(a==BpmUp?1:-1),60,400)));has_report=false;break;
        case Keys:screen=Keyboard;break;case MixView:screen=Mixer;break;case OrderView:screen=Arrangement;break;case ProjectView:screen=Project;break;
        case Previous:case Next:{
            int delta=a==Next?1:-1;
            if(screen==Mixer)grid.model().move(0,delta);
            else{pattern_index=unsigned(riddim_clamp(int(pattern_index)+delta,0,int(song.patternCount()-1)));
                Pattern p{};song.patternAt(pattern_index,p);pattern_id=p.id;grid.model().dimensions(p.steps,uint32_t(song.channelCount()));has_report=false;}
            break;}
        case NewPattern:{
            has_report=false;
            Pattern p{};char b[12];snprintf(b,sizeof b,"P%02u",unsigned(song.patternCount()+1));p.name.assign(b);PatternId id{};
            if(song.addPattern(p,id)==Result::Ok){pattern_index=unsigned(song.patternCount()-1);pattern_id=id;grid.model().select({0,0});status="PATTERN CREATED";}else status="PATTERN CAPACITY REACHED";break;}
        case Erase:{auto ch=channel();auto pos=grid.model().selection();if(ch.id)song.eraseEvent(pattern_id,ch.id,pos.row*ticks_per_step);has_report=false;break;}
        case Rest:grid.model().move(1,0);break;
        case OctDown:case OctUp:octave=unsigned(riddim_clamp(int(octave)+(a==OctUp?1:-1),0,7));keyboard.set_range(12+octave*12,36+octave*12);break;
        case Mute:case Solo:{auto ch=channel();if(a==Mute)ch.mix.mute=!ch.mix.mute;else ch.mix.solo=!ch.mix.solo;song.updateChannel(ch);has_report=false;break;}
        case MasterDown:case MasterUp:{auto m=song.master();m.gain_centidb=int16_t(riddim_clamp(m.gain_centidb+(a==MasterUp?100:-100),-9600,1200));song.setMaster(m);has_report=false;break;}
        case Load:load(c);break;case Builtin:selectSample(kick_id);break;
        case Mode:draft.sample.mode=draft.sample.mode==SampleMode::Loop?SampleMode::OneShot:SampleMode::Loop;break;
        case OrderAdd:has_report=false;if(song.insertOrder(song.orderCount(),{pattern_id,1})==Result::Ok)order_index=unsigned(song.orderCount()-1);else status="ARRANGEMENT FULL";break;
        case OrderRemove:has_report=false;if(song.eraseOrder(order_index)==Result::Ok&&order_index&&order_index>=song.orderCount())--order_index;break;
        case OrderUp:has_report=false;if(order_index&&song.moveOrder(order_index,order_index-1)==Result::Ok)--order_index;break;
        case OrderDown:has_report=false;if(order_index+1<song.orderCount()&&song.moveOrder(order_index,order_index+1)==Result::Ok)++order_index;break;
        case RepeatDown:case RepeatUp:{has_report=false;OrderEntry o{};if(song.orderAt(order_index,o)==Result::Ok){o.repeats=uint8_t(riddim_clamp(int(o.repeats)+(a==RepeatUp?1:-1),1,255));song.updateOrder(order_index,o);}break;}
        }
    }
    bool event(PocketOSAppContext& c,const PocketOSEvent& e){
        if(e.type==PocketOSEventType::Tap){
            for(unsigned i=0;i<button_count;++i)if(buttons[i].r.contains(e.x,e.y)){action(c,buttons[i].action);c.invalidate();return true;}
        }
        if(playing)return false;
        for(unsigned j=0;j<knob_count;++j)if(knobs[j].event(c,e)){changeKnob(j,knobs[j].value());c.invalidate();return true;}
        if(screen==Tracker&&grid.event(c,e))return true;
        if(screen==Keyboard&&keyboard.event(c,e)){has_report=false;return true;}
        if(screen==SampleScreen&&waveform.event(c,e))return true;
        if(screen==Arrangement&&order_grid.event(c,e))return true;
        return false;
    }
};
static Workspace* workspace=nullptr;
static bool active=false;
static bool available(PocketOSAppContext& c){return c.width()>=800&&c.height()>=480;}
static bool open(PocketOSAppContext& c){
    if(!available(c))return false;
    if(!workspace){
#ifdef SPECTACLE_TAB5
        void* p=heap_caps_malloc(sizeof(Workspace),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(p)workspace=new(p) Workspace;
#else
        workspace=new(std::nothrow) Workspace;
#endif
    }
    if(!workspace)return false;
    workspace->screen=Tracker;active=true;c.invalidate();return true;
}
static void exit(PocketOSAppContext& c){
    if(workspace&&active){workspace->stop(c);workspace->keyboard.cancel();workspace->waveform.cancel();for(auto& k:workspace->knobs)k.cancel();}
    active=false;
}
#ifdef POCKETOS_NATIVE_TOUCH_UI
static void reset(){
    if(workspace){workspace->playing=workspace->auditioning=false;workspace->keyboard.cancel();workspace->waveform.cancel();for(auto& k:workspace->knobs)k.cancel();}
    active=false;
}
#endif
}
