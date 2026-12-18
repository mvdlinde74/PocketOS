#pragma once
#include "song_store.h"
#include "synth_runtime.h"
#include "sample_runtime.h"

namespace riddim::v2 {
// Original local approximations, not a General MIDI soundfont or hardware bank.
inline constexpr const char* local_bank_key="RIDDIM.INTERNAL.V1";
inline constexpr const char* preset_names[]={"Soft Keys","Bright Keys","Organ","Pluck","Bass","Strings","Lead","Noise"};
inline constexpr unsigned preset_count=sizeof(preset_names)/sizeof(preset_names[0]);
inline bool sameText(const char* a,const char* b){
    if(!a||!b)return false;
    while(*a&&*a==*b){++a;++b;}return *a==*b;
}
inline bool bankPreset(const BankPatch& bank,SynthPatch& out){
    if(!bank.bank.valid()||!sameText(bank.bank.value,local_bank_key)||bank.program>=preset_count||
       bank.bank_msb||bank.bank_lsb||bank.percussion)return false;
    static constexpr SynthPatch presets[]={
        {Waveform::Triangle,3500,100,{2,180,250,180}},
        {Waveform::Square,5200,150,{3,180,400,120}},
        {Waveform::Sine,6500,0,{5,40,950,90}},
        {Waveform::Triangle,2200,400,{1,100,100,80}},
        {Waveform::Saw,500,450,{3,140,600,90}},
        {Waveform::Saw,1800,150,{180,500,650,500}},
        {Waveform::Square,6500,400,{5,80,850,180}},
        {Waveform::Noise,5500,100,{0,85,0,60}},
    };
    out=presets[bank.program];return true;
}
using SampleResolver=bool (*)(void*,SampleId,PcmAsset&);
struct PreviewReport{size_t frames=0;Level channels[SongStore::channel_capacity]{};Level master{};};

// Temporary bounded clip adapter for the EXISTING PCM submission API. Not the
// production V2 Player or a continuous stream. All scheduling uses exact
// frame boundaries, with distinct voice IDs and stereo mixing. For a loop
// preview first warm up one cycle, then emit the second; the device repeats
// that fixed clip, so future cross-cycle state is not continuous.
class PreviewRenderer{
public:
    static constexpr uint32_t rate=16000;
    static constexpr size_t max_frames=64000;
    static constexpr size_t max_schedule=1024;
    Result render(const SongView& song,PatternId pattern,bool arrangement,bool loop,
                  int16_t* out,size_t capacity,PreviewReport& report,
                  SampleResolver resolve=nullptr,void* user=nullptr){
        if(!out||!capacity||capacity>max_frames||validateSong(song)!=Result::Ok)return Result::Invalid;
        if(song.channelCount()>SongStore::channel_capacity)return Result::Capacity;
        if(arrangement&&loop)return Result::Unsupported;
        uint64_t ticks=0;
        Pattern p{};
        if(arrangement){
            if(!song.orderCount())return Result::NotFound;
            const auto r=orderTicks(song,ticks);if(r!=Result::Ok)return r;
        }else{
            if(findPattern(song,pattern,p)!=Result::Ok)return Result::NotFound;
            ticks=p.lengthTicks();
        }
        Frame total=0,skip=0;
        if(!frameAtTick(ticks*(loop?2u:1u),rate,song.bpm(),total)||
           (loop&&!frameAtTick(ticks,rate,song.bpm(),skip))||total<=skip||
           total-skip>capacity)return Result::Capacity;
        const auto count=unsigned(song.channelCount());
        bool solo=false;
        for(unsigned c=0;c<count;++c){
            if(song.channelAt(c,channels_[c])!=Result::Ok)return Result::Invalid;
            solo|=channels_[c].mix.solo;
            Instrument inst{};
            if(findInstrument(song,channels_[c].instrument,inst)!=Result::Ok)return Result::Invalid;
            synths_[c].panic(0);samples_[c].panic(0);
            if(inst.type==InstrumentType::Sample){
                Sample meta{};PcmAsset asset{};
                if(findSample(song,inst.sample.sample,meta)!=Result::Ok||!resolve||!resolve(user,meta.id,asset))return Result::Unavailable;
                const auto r=samples_[c].prepare({rate},inst.sample,meta,asset,4);if(r!=Result::Ok)return r;
                runtime_[c]=&samples_[c];
            }else{
                SynthPatch patch=inst.synth;
                if(inst.type==InstrumentType::Bank&&!bankPreset(inst.bank,patch))return Result::Unavailable;
                const auto r=synths_[c].prepare({rate},patch,4);if(r!=Result::Ok)return r;
                runtime_[c]=&synths_[c];
            }
        }
        schedule_count_=0;serial_=0;
        uint64_t base=0;
        if(arrangement){
            for(size_t n=0;n<song.orderCount();++n){
                OrderEntry entry{};song.orderAt(n,entry);findPattern(song,entry.pattern,p);
                for(unsigned rep=0;rep<entry.repeats;++rep){
                    const auto r=append(song,p,base,total,count);if(r!=Result::Ok)return r;
                    base+=p.lengthTicks();
                }
            }
        }else{
            const auto r=append(song,p,0,total,count);if(r!=Result::Ok)return r;
            if(loop){const auto r2=append(song,p,ticks,total,count);if(r2!=Result::Ok)return r2;}
        }
        for(size_t i=1;i<schedule_count_;++i){
            const auto x=schedule_[i];size_t j=i;
            while(j&&before(x,schedule_[j-1])){schedule_[j]=schedule_[j-1];--j;}schedule_[j]=x;
        }
        float left[SongStore::channel_capacity]{},right[SongStore::channel_capacity]{};
        for(unsigned c=0;c<count;++c){
            const auto m=channels_[c].mix;
            const float gain=m.mute||(solo&&!m.solo)?0.0f:powf(10.0f,m.gain_centidb/2000.0f);
            left[c]=gain*(m.pan_permille>0?1-m.pan_permille/1000.0f:1);
            right[c]=gain*(m.pan_permille<0?1+m.pan_permille/1000.0f:1);
        }
        const float master=song.master().mute?0:powf(10.0f,song.master().gain_centidb/2000.0f);
        PreviewReport result{};result.frames=size_t(total-skip);
        result.master.available=true;
        for(unsigned c=0;c<count;++c)result.channels[c].available=true;
        int64_t peaks[SongStore::channel_capacity+1][2]{};
        size_t next=0,at=0;Frame frame=0;
        while(frame<total){
            while(next<schedule_count_&&schedule_[next].frame==frame){
                const auto& e=schedule_[next++];auto* r=runtime_[e.channel];
                if(e.kind==On){
                    const auto status=r->noteOn(e.voice,e.pitch,e.velocity,frame);if(status!=Result::Ok)return status;
                }else if(e.kind==Off)r->noteOff(e.voice,frame);
                else r->releaseAll(frame);
            }
            Frame end=frame+64;if(end>total)end=total;
            if(frame<skip&&end>skip)end=skip;
            if(next<schedule_count_&&schedule_[next].frame<end)end=schedule_[next].frame;
            const size_t n=size_t(end-frame);
            int64_t mix[64][2]{};
            for(unsigned c=0;c<count;++c){
                StereoFrame block[64];runtime_[c]->render(block,n);
                for(size_t i=0;i<n;++i){
                    const int64_t l=int64_t(double(block[i].left)*left[c]),r=int64_t(double(block[i].right)*right[c]);
                    mix[i][0]+=l;mix[i][1]+=r;
                    if(frame>=skip){peak(peaks[c][0],l);peak(peaks[c][1],r);}
                }
            }
            if(frame>=skip)for(size_t i=0;i<n;++i){
                const int64_t l=int64_t(double(mix[i][0])*master),r=int64_t(double(mix[i][1])*master);
                peak(peaks[count][0],l);peak(peaks[count][1],r);
                out[at++]=pcm(l);out[at++]=pcm(r);
            }
            frame=end;
        }
        for(unsigned c=0;c<count;++c)levels(result.channels[c],peaks[c]);
        levels(result.master,peaks[count]);
        for(unsigned c=0;c<count;++c)runtime_[c]->panic(total);
        report=result;return Result::Ok;
    }
private:
    enum Kind:uint8_t{Off,Release,On};
    struct Scheduled{Frame frame=0;VoiceId voice{};uint8_t channel=0;Kind kind=Off;uint8_t pitch=0,velocity=0;};
    static bool before(const Scheduled& a,const Scheduled& b){
        return a.frame<b.frame||(a.frame==b.frame&&(a.kind<b.kind||(a.kind==b.kind&&a.channel<b.channel)));
    }
    Result append(const SongView& song,const Pattern& p,uint64_t base,Frame total,unsigned count){
        size_t n=0;if(song.eventCount(p.id,n)!=Result::Ok)return Result::Invalid;
        for(size_t j=0;j<n;++j){
            Event e{};if(song.eventAt(p.id,j,e)!=Result::Ok)return Result::Invalid;
            unsigned c=0;while(c<count&&channels_[c].id!=e.channel)++c;if(c==count)return Result::Invalid;
            Frame start=0,end=0;if(!frameAtTick(base+e.tick,rate,song.bpm(),start))return Result::Invalid;
            if(start>=total)continue;
            if(e.type==EventType::Release){if(schedule_count_==max_schedule)return Result::Capacity;schedule_[schedule_count_++]={start,{},uint8_t(c),Release};continue;}
            if(!frameAtTick(base+e.tick+e.duration,rate,song.bpm(),end))return Result::Invalid;
            if(end<=start)end=start+1;
            if(schedule_count_==max_schedule)return Result::Capacity;
            const VoiceId id{++serial_};schedule_[schedule_count_++]={start,id,uint8_t(c),On,e.pitch,e.velocity};
            if(end<total){if(schedule_count_==max_schedule)return Result::Capacity;schedule_[schedule_count_++]={end,id,uint8_t(c),Off};}
        }
        return Result::Ok;
    }
    static void peak(int64_t& p,int64_t x){if(x<0)x=-x;if(x>p)p=x;}
    static int16_t pcm(int64_t x){x/=32768;return int16_t(x>32767?32767:x<-32768?-32768:x);}
    static int16_t db(int64_t x){
        if(!x)return -9600;
        const float v=2000*log10f(float(x)/1073741824.0f);
        return v<-9600?-9600:v>32767?32767:int16_t(v);
    }
    static void levels(Level& level,const int64_t* p){
        level.peak_left_centidbfs=db(p[0]);level.peak_right_centidbfs=db(p[1]);level.clipped=p[0]>=1073741824||p[1]>=1073741824;
    }
    Channel channels_[SongStore::channel_capacity]{};
    SynthRuntime synths_[SongStore::channel_capacity]{};
    SampleRuntime samples_[SongStore::channel_capacity]{};
    InstrumentRuntime* runtime_[SongStore::channel_capacity]{};
    Scheduled schedule_[max_schedule]{};size_t schedule_count_=0;uint32_t serial_=0;
};
} // namespace riddim::v2
