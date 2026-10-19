import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import vm from 'node:vm';

let Processor;
const clock = {
  currentFrame: 0,
  AudioWorkletProcessor: class {
    constructor() {
      this.messages = [];
      this.port = {postMessage: message => this.messages.push(message), close() {}};
    }
  },
  registerProcessor(name, implementation) {
    assert.equal(name, 'fa18-pcm'); Processor = implementation;
  }
};
vm.runInNewContext(readFileSync(new URL('../../web/fa18-pcm-worklet.js', import.meta.url), 'utf8'), clock);
const value = frame => (frame % 1000) - 500;
function publish(p, startFrame, sourceFrame, frames = 960) {
  const samples = new Float32Array(2 * frames);
  for (let i = 0; i < frames; ++i) {
    samples[2 * i] = value(sourceFrame + i) / 32768;
    samples[2 * i + 1] = -value(sourceFrame + i) / 32768;
  }
  p.port.onmessage({data: {kind: 'pcm', id: 0, startFrame, sourceFrame, frames, samples}});
  assert.equal(p.messages.at(-1).kind, 'recycle');
}
function render(p, startFrame, sourceFrame = null) {
  clock.currentFrame = startFrame;
  const output = [new Float32Array(128), new Float32Array(128)];
  assert.equal(p.process([], [output]), true);
  for (let i = 0; i < 128; ++i) {
    const expected = sourceFrame === null ? 0 : value(sourceFrame + i) / 32768;
    assert(output[0][i] === expected);
    assert(output[1][i] === -expected);
  }
}

// Non-power-of-two PAL blocks cross device quanta without gaps or splicing.
let p = new Processor();
publish(p, 256, 0); publish(p, 1216, 960);
render(p, 0); render(p, 128);
assert.equal(p.underrunFrames, 0);
for (let frame = 256; frame < 2176; frame += 128) render(p, frame, frame - 256);
assert.equal(p.playedFrames, 1920); assert.equal(p.underrunFrames, 0);
assert.equal(p.sourceEnd, 1920);
p.port.onmessage({data: {kind: 'snapshot', id: 1}});
const snapshot = p.messages.at(-1);
assert.equal(snapshot.sourceEnd, 1920);
for (let i = 0; i < 128; ++i) assert.equal(snapshot.samples[2 * i], value(1792 + i));

// A catch-up burst must not clip still-playable samples to a queue ceiling.
clock.currentFrame = 0; p = new Processor();
for (let i = 0; i < 8; ++i) publish(p, 1024 + 960 * i, 960 * i);
for (let frame = 1024; frame < 8704; frame += 128) render(p, frame, frame - 1024);
assert.equal(p.playedFrames, 7680); assert.equal(p.lateFrames, 0);

// Only samples whose device timestamps have passed are retired after a stall.
clock.currentFrame = 512; p = new Processor();
publish(p, 0, 0);
assert.equal(p.lateFrames, 512);
render(p, 512, 512);
clock.currentFrame = 4096; publish(p, 960, 960);
assert.equal(p.lateFrames, 1472);
publish(p, 4096, 4096); render(p, 4096, 4096);

// Absolute frame tags distinguish old samples after the ring wraps.
clock.currentFrame = 16000; p = new Processor();
publish(p, 16128, 0); publish(p, 17088, 960);
for (let frame = 16128; frame < 18048; frame += 128) render(p, frame, frame - 16128);
assert.equal(p.playedFrames, 1920); assert.equal(p.underrunFrames, 0);
clock.currentFrame = 0; p = new Processor();
publish(p, 16384, 0);
assert(p.messages.some(message => message.kind === 'error'));
p.port.onmessage({data: {kind: 'stop'}});
assert.equal(p.process([], [[new Float32Array(128), new Float32Array(128)]]), false);
console.log('AudioWorklet PAL/device boundaries, burst continuity, deadline retirement, snapshots, ring wrap and stop pass');
