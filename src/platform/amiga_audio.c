/* Original signed eight-bit samples, periods and volumes on all four Paula
 * channels. audio.device owns DMA; no AHI or software PCM output is involved. */
#include "platform/amiga.h"
#include "platform/amiga_os.h"
#include "platform/amiga_audio_buffers.h"
#include <devices/audio.h>
#include <exec/memory.h>
#include <exec/errors.h>
#include <proto/exec.h>
#include <string.h>
#include <stdio.h>

enum { BUFFER_BYTES=131072,POOL_BYTES=4*2*BUFFER_BYTES };
static UBYTE *buffer(NativeAmigaAudio *a,unsigned channel,unsigned slot) {
    return a->chip_pool+(channel*2+slot)*BUFFER_BYTES;
}
static int command(NativeAmigaAudio *a,unsigned channels,unsigned cmd,unsigned flags,unsigned period,unsigned volume) {
    struct IOAudio *r=a->control;
    r->ioa_Request.io_Unit=(struct Unit *)(ULONG)channels;
    r->ioa_Request.io_Command=cmd;r->ioa_Request.io_Flags=flags;
    r->ioa_Period=period;r->ioa_Volume=volume;
    return DoIO((struct IORequest *)r)==0;
}
static int reap(NativeAmigaAudio *a,unsigned channel,unsigned slot) {
    if(!a->sent[channel][slot]) return 1;
    const BYTE error=WaitIO((struct IORequest *)a->request[channel][slot]);
    a->sent[channel][slot]=0;
    return error==0 || error==IOERR_ABORTED;
}
/* The game task must never wait for a waveform to finish: title/menu input
 * and Intuition stay responsive while Paula repeats the current buffer.
 * Flush/close use reap() after cancelling their requests; replacement uses
 * this completion probe and only reuses a buffer once audio.device has replied. */
static int reap_ready(NativeAmigaAudio *a,unsigned channel,unsigned slot) {
    if(!a->sent[channel][slot]) return 1;
    if(!CheckIO((struct IORequest *)a->request[channel][slot])) return 0;
    if(reap(a,channel,slot)) return 1;
    a->failed=1;return 0;
}
static int update_ready(NativeAmigaAudio *a,unsigned channel) {
    if(!a->update_sent[channel]) return 1;
    struct IOAudio *r=a->update[channel];
    if(!CheckIO((struct IORequest *)r)) return 0;
    const BYTE error=WaitIO((struct IORequest *)r);
    a->update_sent[channel]=0;
    if(error==0 || error==IOERR_ABORTED) return 1;
    a->failed=1;return 0;
}
static void update_cancel(NativeAmigaAudio *a,unsigned channel) {
    if(!a->update_sent[channel]) return;
    struct IOAudio *r=a->update[channel];
    if(!CheckIO((struct IORequest *)r)) AbortIO((struct IORequest *)r);
    const BYTE error=WaitIO((struct IORequest *)r);
    if(error!=0 && error!=IOERR_ABORTED) a->failed=1;
    a->update_sent[channel]=0;
}
static void flush(NativeAmigaAudio *a,unsigned channel) {
    if(!command(a,1u<<channel,CMD_FLUSH,0,0,0)) a->failed=1;
    for(unsigned i=0;i<2;++i) if(!reap(a,channel,i)) a->failed=1;
    a->has_last[channel]=0;a->output_valid[channel]=0;a->next[channel]=0;
}
int native_amiga_audio_open(NativeAmigaAudio *a,char *error,size_t capacity) {
    a->port=CreateMsgPort();
    if(a->port) a->control=(struct IOAudio *)CreateIORequest(a->port,sizeof(struct IOAudio));
    UBYTE channels=15;
    if(a->control) {
        a->control->ioa_Request.io_Message.mn_Node.ln_Pri=0;
        a->control->ioa_Request.io_Flags=ADIOF_NOWAIT;
        a->control->ioa_Data=&channels;a->control->ioa_Length=1;
        a->opened=OpenDevice(AUDIONAME,0,(struct IORequest *)a->control,0)==0;
    }
    if(!a->opened) {snprintf(error,capacity,"Cannot allocate four Paula channels through audio.device");return 0;}
    a->chip_pool=AllocVec(POOL_BYTES,MEMF_CHIP|MEMF_CLEAR);
    if(!a->chip_pool || ((ULONG)a->chip_pool&1u) || (ULONG)a->chip_pool+POOL_BYTES>0x1000000UL ||
        !(TypeOfMem(a->chip_pool)&MEMF_CHIP)) {
        snprintf(error,capacity,"Cannot reserve 1 MiB DMA-addressable Chip RAM for Paula sample buffers");return 0;
    }
    for(unsigned c=0;c<4;++c) for(unsigned i=0;i<2;++i) {
        struct IOAudio *r=(struct IOAudio *)CreateIORequest(a->port,sizeof(struct IOAudio));
        a->request[c][i]=r;
        if(!r) {snprintf(error,capacity,"Cannot allocate Paula I/O requests");return 0;}
        r->ioa_Request.io_Device=a->control->ioa_Request.io_Device;
        r->ioa_Request.io_Unit=(struct Unit *)(ULONG)(1u<<c);
        r->ioa_AllocKey=a->control->ioa_AllocKey;
    }
    for(unsigned c=0;c<4;++c) {
        struct IOAudio *r=(struct IOAudio *)CreateIORequest(a->port,sizeof(struct IOAudio));
        a->update[c]=r;
        if(!r) {snprintf(error,capacity,"Cannot allocate Paula control request");return 0;}
        r->ioa_Request.io_Device=a->control->ioa_Request.io_Device;
        r->ioa_Request.io_Unit=(struct Unit *)(ULONG)(1u<<c);
        r->ioa_AllocKey=a->control->ioa_AllocKey;
    }
    return 1;
}
int native_amiga_audio_update(NativeAmigaAudio *a,const NativeAudio *voices) {
    for(unsigned c=0;c<4;++c) {
        if(!update_ready(a,c)) continue;
        if(!a->has_last[c]) continue;
        const unsigned period=(uint16_t)voices->channels[c].period;
        const unsigned volume=(uint16_t)voices->channels[c].volume;
        const unsigned clipped=volume&64u?64u:volume&63u;
        if(a->output_valid[c] && a->period[c]==period && a->volume[c]==clipped) continue;
        struct IOAudio *r=a->update[c];
        r->ioa_Request.io_Command=ADCMD_PERVOL;r->ioa_Request.io_Flags=0;
        r->ioa_Period=period;r->ioa_Volume=clipped;
        SendIO((struct IORequest *)r);a->update_sent[c]=1;
        a->period[c]=period;a->volume[c]=clipped;a->output_valid[c]=1;
    }
    return !a->failed;
}
void native_amiga_audio_event(void *context,const NativeAudioEvent *event) {
    NativeAmigaAudio *a=context;const unsigned c=event->channel;
    if(a->failed || c>=4) return;
    if(event->kind==NATIVE_AUDIO_STOP || !event->sample.active) {flush(a,c);return;}
    const unsigned bytes=event->buffer.bytes;
    if(!bytes || bytes>BUFFER_BYTES-2 || (bytes&1u) || !event->buffer.data) {a->failed=1;return;}
    const unsigned previous=a->last[c],slot=a->next[c];
    /* Identical next buffers are the original waveform loop. Keep DMA running;
     * period/volume publications still reach Paula every PAL tick. Compare
     * bytes directly: hashing every loop first adds a multiply per sample
     * without replacing this exact check, including mutable source buffers. */
    if(a->has_last[c] && a->lengths[c][previous]==bytes &&
        native_amiga_audio_equal(buffer(a,c,previous),event->buffer.data,bytes)) return;
    if(!reap_ready(a,c,slot)) {
        /* The waveform before the current one is still finishing its cycle. Dropping the handoff would leave the
         * old buffer repeating (the music goes silent until some other voice event restarts it): cancel the old
         * waveform instead, so the queued current one starts now, and reuse its buffer. */
        if(a->failed) return;
        AbortIO((struct IORequest *)a->request[c][slot]);
        if(!reap(a,c,slot)) {a->failed=1;return;}
    }
    memcpy(buffer(a,c,slot),event->buffer.data,bytes);
    struct IOAudio *r=a->request[c][slot];
    r->ioa_Request.io_Command=CMD_WRITE;r->ioa_Request.io_Flags=ADIOF_PERVOL;
    r->ioa_Data=buffer(a,c,slot);r->ioa_Length=bytes;
    r->ioa_Period=(uint16_t)event->sample.output.period;
    const unsigned volume=(uint16_t)event->sample.output.volume;
    r->ioa_Volume=volume&64u?64u:volume&63u;r->ioa_Cycles=0;
    SendIO((struct IORequest *)r);a->sent[c][slot]=1;++a->submissions;
    /* Queue the replacement before finishing the previous waveform's cycle. */
    if(a->has_last[c] && !command(a,1u<<c,ADCMD_FINISH,ADIOF_SYNCCYCLE,0,0)) a->failed=1;
    a->lengths[c][slot]=bytes;
    a->last[c]=slot;a->next[c]=slot^1u;a->has_last[c]=1;
}
void native_amiga_audio_close(NativeAmigaAudio *a) {
    if(a->opened) {
        for(unsigned c=0;c<4;++c) update_cancel(a,c);
        for(unsigned c=0;c<4;++c) flush(a,c);
        a->control->ioa_Request.io_Unit=(struct Unit *)15;
        CloseDevice((struct IORequest *)a->control);
    }
    for(unsigned c=0;c<4;++c) for(unsigned i=0;i<2;++i)
        if(a->request[c][i]) DeleteIORequest((struct IORequest *)a->request[c][i]);
    for(unsigned c=0;c<4;++c) if(a->update[c]) DeleteIORequest((struct IORequest *)a->update[c]);
    if(a->control) DeleteIORequest((struct IORequest *)a->control);
    if(a->chip_pool) FreeVec(a->chip_pool);
    if(a->port) DeleteMsgPort(a->port);
    memset(a,0,sizeof *a);
}
