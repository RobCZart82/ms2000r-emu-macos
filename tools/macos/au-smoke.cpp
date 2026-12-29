#include <AudioToolbox/AudioToolbox.h>
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
static void check(OSStatus status, const char* operation) {
    if (status != noErr) { std::fprintf(stderr, "%s: %d\n", operation, (int)status); std::exit(1); }
}
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    auto module = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!module) { std::puts(dlerror()); return 1; }
    auto factory = reinterpret_cast<AudioComponentFactoryFunction>(dlsym(module, "MS2000RAUFactory"));
    if (!factory) return 1;
    AudioComponentDescription desc{kAudioUnitType_MusicDevice, 0x4d733272, 0x4d73656d, 0, 0};
    auto component = AudioComponentRegister(&desc, CFSTR("MS2000R release smoke"), 0x0000090a, factory);
    if (!component) return 1;
    AudioUnit unit{};
    check(AudioComponentInstanceNew(component, &unit), "instantiate");
    AudioStreamBasicDescription format{};
    UInt32 size = sizeof(format);
    check(AudioUnitGetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &format, &size), "format");
    format.mSampleRate = 48000;
    check(AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &format, sizeof(format)), "sample rate");
    check(AudioUnitInitialize(unit), "initialize");
    constexpr unsigned block = 512;
    float peak = 0;
    const bool planar = format.mFormatFlags & kAudioFormatFlagIsNonInterleaved;
    if (format.mChannelsPerFrame != 2 || format.mBitsPerChannel != 32 || !(format.mFormatFlags & kAudioFormatFlagIsFloat)) return 2;
    struct { UInt32 count; AudioBuffer buffers[2]; } buffers{};
    float left[block * 2]{}, right[block]{};
    for (unsigned frame = 0; frame < 48000 * 8; frame += block) {
        if (frame / block == 400) check(MusicDeviceMIDIEvent(unit, 0x90, 60, 100, 0), "note on");
        if (frame / block == 650) check(MusicDeviceMIDIEvent(unit, 0x80, 60, 0, 0), "note off");
        buffers.count = planar ? 2 : 1;
        buffers.buffers[0] = {planar ? 1u : 2u, block * 4u * (planar ? 1u : 2u), left};
        buffers.buffers[1] = {1, block * sizeof(float), right};
        AudioTimeStamp time{};
        time.mFlags = kAudioTimeStampSampleTimeValid;
        time.mSampleTime = frame;
        AudioUnitRenderActionFlags flags = 0;
        check(AudioUnitRender(unit, &flags, &time, 0, block, reinterpret_cast<AudioBufferList*>(&buffers)), "render");
        if (frame / block >= 400) {
            for (unsigned i = 0; i < block * (planar ? 1u : 2u); ++i) peak = std::fmax(peak, std::fabs(left[i]));
            if (planar) for (float sample : right) peak = std::fmax(peak, std::fabs(sample));
        }
    }
    std::printf("AU peak: %.6f\n", peak);
    check(AudioUnitUninitialize(unit), "uninitialize");
    check(AudioComponentInstanceDispose(unit), "dispose");
    return peak > 0.001f && peak < 1.0f ? 0 : 1;
}
