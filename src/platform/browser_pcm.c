#include "platform/browser_pcm.h"
#include <emscripten.h>
#include <SDL3/SDL.h>

EM_ASYNC_JS(int,native_browser_pcm_open,(unsigned rate,char *error,size_t capacity),{
    let context = Module['fa18AudioContext'];
    let node;
    try {
        if (!context || !context.audioWorklet)
            throw new Error('AudioWorklet requires HTTPS or localhost and a supported browser');
        if (context.sampleRate !== rate)
            throw new Error('Audio context sample rate does not match the native PCM rate');
        await context.resume();
        await context.audioWorklet.addModule(new URL('fa18-pcm-worklet.js', document.baseURI));
        node = new AudioWorkletNode(context, 'fa18-pcm', {
            numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2]
        });
        const blockFrames = rate / 50;
        const state = {context, node, blockFrames, free: 16, submitted: 0, origin: null,
            error: '', requests: new Map(), requestId: 0, slots: []};
        for (let id = 0; id < 16; ++id) {
            state.slots.push({available: true, packet: {kind: 'pcm', id, frames: blockFrames,
                startFrame: 0, sourceFrame: 0, samples: new Float32Array(2 * blockFrames)}});
        }
        node.port.onmessage = event => {
            const packet = event.data;
            if (packet.kind === 'recycle') {
                const slot = state.slots[packet.id];
                slot.packet.samples = packet.samples;
                slot.available = true; ++state.free;
            } else if (packet.kind === 'snapshot') {
                const resolve = state.requests.get(packet.id);
                if (resolve) {state.requests.delete(packet.id); resolve(packet);}
            } else if (packet.kind === 'error') state.error = packet.message;
        };
        node.onprocessorerror = () => {state.error = 'AudioWorklet processor failed';};
        state.snapshot = () => new Promise(resolve => {
            const id = ++state.requestId;
            state.requests.set(id, resolve);
            node.port.postMessage({kind: 'snapshot', id});
        });
        Module['fa18Pcm'] = state;
        node.connect(context.destination);
        return 1;
    } catch (failure) {
        if (node) {node.disconnect(); node.port.close();}
        if (context) await context.close();
        stringToUTF8('Cannot open browser PCM: ' + failure.message, error, capacity);
        return 0;
    }
});

EM_JS(int,native_browser_pcm_can_write,(unsigned frames),{
    const state = Module['fa18Pcm'];
    // A failed device must reach write's loud error path rather than leaving
    // the main loop indefinitely waiting for a transport buffer.
    return !state || !!state.error || frames !== state.blockFrames || state.free > 0;
});

EM_JS(void,native_browser_pcm_start,(void),{
    const state = Module['fa18Pcm'];
    // PAL blocks are published after their 20 ms interval on a 60 Hz loop.
    // Reserve four PAL intervals for that phase, rendering and transport;
    // this is a fixed clock offset, never a per-write queue trim/prefill.
    if (state) state.origin = Math.ceil(state.context.currentTime * state.context.sampleRate) +
                              Math.ceil(state.context.sampleRate * 0.080);
});

EM_JS(int,write_browser_pcm,(const int16_t *samples,unsigned frames),{
    const state = Module['fa18Pcm'];
    if (!state || state.error) return 0;
    if (frames !== state.blockFrames) {
        state.error = 'Browser PCM publication is not one complete PAL block'; return 0;
    }
    let slot;
    for (const entry of state.slots) if (entry.available) {slot = entry; break;}
    if (!slot) {state.error = 'Fixed browser PCM transport pool exhausted'; return 0;}
    if (state.origin === null) {
        state.error = 'Browser PCM gameplay clock was not started'; return 0;
    }
    const packet = slot.packet;
    packet.sourceFrame = state.submitted;
    packet.startFrame = state.origin + state.submitted;
    for (let i = 0; i < 2 * frames; ++i) packet.samples[i] = HEAP16[(samples >> 1) + i] / 32768;
    state.submitted += frames;
    slot.available = false; --state.free;
    state.node.port.postMessage(packet, [packet.samples.buffer]);
    return 1;
});

EM_JS(void,browser_pcm_error,(char *error,size_t capacity),{
    const state = Module['fa18Pcm'];
    stringToUTF8(state ? state.error : 'Browser PCM is not initialized', error, capacity);
});

int native_browser_pcm_write(const int16_t *samples,unsigned frames) {
    if(write_browser_pcm(samples,frames)) return 1;
    char error[256];browser_pcm_error(error,sizeof error);
    SDL_SetError("%s",error);return 0;
}

EM_JS(void,native_browser_pcm_close,(void),{
    const state = Module['fa18Pcm'];
    if (!state) return;
    state.node.port.postMessage({kind: 'stop'});
    state.node.disconnect();state.node.port.close();
    state.context.close().catch(error => Module['printErr']('Cannot close browser PCM: ' + error.message));
});
