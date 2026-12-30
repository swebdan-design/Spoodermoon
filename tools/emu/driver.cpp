// Headless melonDS driver: scripted input, screenshots, audio capture and RAM access.
// Reads commands on stdin and answers on stdout. Links against the melonDS core (GPLv3),
// so this file is GPLv3 too. It is a development tool and is never part of the ROM.
//   run N KEYMASK     run N frames holding KEYMASK (DS key bits, 1 = pressed)
//   touch X Y | untouch
//   shot FILE.ppm     256x384, top screen above bottom
//   peek ADDR N       print N 32-bit words of main RAM
//   poke ADDR VALUE   write a 32-bit word
//   wav FILE | wavstop    capture 16-bit stereo audio
//   gpu               polygon and vertex counts of the last frame
//   quit
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>
#include <vector>
#include "Args.h"
#include "NDS.h"
#include "NDSCart.h"
#include "GPU.h"
#include "GPU_Soft.h"
#include "SPU.h"
#include "Platform.h"
using namespace melonDS;

namespace melonDS::Platform {
static bool stopped = false, verbose = false;
void SignalStop(StopReason r, void*) { stopped = true; fprintf(stderr, "emulator stop, reason %d\n", (int)r); }
std::string GetLocalFilePath(const std::string& f) { return f; }
static FILE* F(FileHandle* f) { return (FILE*)f; }
FileHandle* OpenFile(const std::string& p, FileMode m) {
    bool ex = FileExists(p);
    if ((m & NoCreate) && !ex) return nullptr;
    const char* s = !(m & Write) ? "rb" : (m & Append) ? "ab" : ((m & Preserve) && ex) ? "r+b" : (m & Read) ? "w+b" : "wb";
    return (FileHandle*)fopen(p.c_str(), s);
}
FileHandle* OpenLocalFile(const std::string& p, FileMode m) { return OpenFile(p, m); }
bool FileExists(const std::string& p) { FILE* f = fopen(p.c_str(), "rb"); if (f) fclose(f); return f; }
bool LocalFileExists(const std::string& p) { return FileExists(p); }
bool CheckFileWritable(const std::string&) { return true; }
bool CheckLocalFileWritable(const std::string&) { return true; }
bool CloseFile(FileHandle* f) { return fclose(F(f)) == 0; }
bool IsEndOfFile(FileHandle* f) { return feof(F(f)); }
bool FileReadLine(char* s, int n, FileHandle* f) { return fgets(s, n, F(f)); }
u64 FilePosition(FileHandle* f) { return ftell(F(f)); }
bool FileSeek(FileHandle* f, s64 o, FileSeekOrigin w) { return !fseeko(F(f), o, w == FileSeekOrigin::Start ? SEEK_SET : w == FileSeekOrigin::Current ? SEEK_CUR : SEEK_END); }
void FileRewind(FileHandle* f) { rewind(F(f)); }
u64 FileRead(void* d, u64 s, u64 n, FileHandle* f) { return fread(d, s, n, F(f)); }
bool FileFlush(FileHandle* f) { return !fflush(F(f)); }
u64 FileWrite(const void* d, u64 s, u64 n, FileHandle* f) { return fwrite(d, s, n, F(f)); }
u64 FileWriteFormatted(FileHandle* f, const char* fmt, ...) { va_list a; va_start(a, fmt); int r = vfprintf(F(f), fmt, a); va_end(a); return r; }
u64 FileLength(FileHandle* f) { off_t p = ftello(F(f)); fseeko(F(f), 0, SEEK_END); off_t n = ftello(F(f)); fseeko(F(f), p, SEEK_SET); return n; }
void Log(LogLevel l, const char* fmt, ...) { if (!verbose && l < Warn) return; va_list a; va_start(a, fmt); vfprintf(stderr, fmt, a); va_end(a); }
Thread* Thread_Create(std::function<void()> f) { return (Thread*)new std::thread(f); }
void Thread_Wait(Thread* t) { auto* s = (std::thread*)t; if (s->joinable()) s->join(); }
void Thread_Free(Thread* t) { Thread_Wait(t); delete (std::thread*)t; }
struct Sem { std::mutex m; std::condition_variable c; int n = 0; };
Semaphore* Semaphore_Create() { return (Semaphore*)new Sem; }
void Semaphore_Free(Semaphore* s) { delete (Sem*)s; }
void Semaphore_Reset(Semaphore* s) { std::lock_guard l(((Sem*)s)->m); ((Sem*)s)->n = 0; }
void Semaphore_Wait(Semaphore* p) { auto* s = (Sem*)p; std::unique_lock l(s->m); s->c.wait(l, [&] { return s->n > 0; }); s->n--; }
bool Semaphore_TryWait(Semaphore* p, int ms) { auto* s = (Sem*)p; std::unique_lock l(s->m); if (!s->c.wait_for(l, std::chrono::milliseconds(ms), [&] { return s->n > 0; })) return false; s->n--; return true; }
void Semaphore_Post(Semaphore* p, int n) { auto* s = (Sem*)p; { std::lock_guard l(s->m); s->n += n; } s->c.notify_all(); }
Mutex* Mutex_Create() { return (Mutex*)new std::mutex; }
void Mutex_Free(Mutex* m) { delete (std::mutex*)m; }
void Mutex_Lock(Mutex* m) { ((std::mutex*)m)->lock(); }
void Mutex_Unlock(Mutex* m) { ((std::mutex*)m)->unlock(); }
bool Mutex_TryLock(Mutex* m) { return ((std::mutex*)m)->try_lock(); }
void Sleep(u64 us) { std::this_thread::sleep_for(std::chrono::microseconds(us)); }
u64 GetUSCount() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
u64 GetMSCount() { return GetUSCount() / 1000; }
void WriteNDSSave(const u8*, u32, u32, u32, void*) {}
void WriteGBASave(const u8*, u32, u32, u32, void*) {}
void WriteFirmware(const Firmware&, u32, u32, void*) {}
void WriteDateTime(int, int, int, int, int, int, void*) {}
void MP_Begin(void*) {} void MP_End(void*) {}
int MP_SendPacket(u8*, int, u64, void*) { return 0; }
int MP_RecvPacket(u8*, u64*, void*) { return 0; }
int MP_SendCmd(u8*, int, u64, void*) { return 0; }
int MP_SendReply(u8*, int, u64, u16, void*) { return 0; }
int MP_SendAck(u8*, int, u64, void*) { return 0; }
int MP_RecvHostPacket(u8*, u64*, void*) { return 0; }
u16 MP_RecvReplies(u8*, u64, u16, void*) { return 0; }
int Net_SendPacket(u8*, int, void*) { return 0; }
int Net_RecvPacket(u8*, void*) { return 0; }
void Camera_Start(int, void*) {} void Camera_Stop(int, void*) {}
void Camera_CaptureFrame(int, u32*, int, int, bool, void*) {}
void Mic_Start(void*) {} void Mic_Stop(void*) {}
int Mic_ReadInput(s16*, int, void*) { return 0; }
AACDecoder* AAC_Init() { return nullptr; }
void AAC_DeInit(AACDecoder*) {}
bool AAC_Configure(AACDecoder*, int, int) { return false; }
bool AAC_DecodeFrame(AACDecoder*, const void*, int, void*, int) { return false; }
bool Addon_KeyDown(KeyType, void*) { return false; }
void Addon_RumbleStart(u32, void*) {} void Addon_RumbleStop(void*) {}
float Addon_MotionQuery(MotionQueryType, void*) { return 0; }
DynamicLibrary* DynamicLibrary_Load(const char*) { return nullptr; }
void DynamicLibrary_Unload(DynamicLibrary*) {}
void* DynamicLibrary_LoadFunction(DynamicLibrary*, const char*) { return nullptr; }
}

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: spoodemu game.nds [sdcard.img]\n"); return 2; }
    Platform::verbose = getenv("EMU_VERBOSE");
    std::ifstream in(argv[1], std::ios::binary);
    std::vector<char> rom((std::istreambuf_iterator<char>(in)), {});
    if (rom.empty()) { fprintf(stderr, "cannot read ROM\n"); return 2; }
    NDSArgs args; args.JIT = std::nullopt;
    auto nds = std::make_unique<NDS>(std::move(args));
    nds->GPU.SetRenderer(std::make_unique<SoftRenderer>(*nds));
    NDSCart::NDSCartArgs ca;
    if (argc > 2) ca.SDCard = FATStorageArgs{argv[2], 0, false, std::nullopt};
    auto cart = NDSCart::ParseROM((const u8*)rom.data(), rom.size(), nullptr, std::move(ca));
    if (!cart) { fprintf(stderr, "bad ROM\n"); return 2; }
    nds->SetNDSCart(std::move(cart));
    nds->Reset(); nds->SetupDirectBoot("SpooderMoon.nds"); nds->Start();
    FILE* wav = nullptr; u32 wavn = 0; std::string line;
    puts("ready"); fflush(stdout);
    while (std::getline(std::cin, line)) {
        std::istringstream s(line); std::string c; s >> c;
        if (c == "run") {
            int n = 1; std::string k = "0"; s >> n >> k;
            nds->SetKeyMask(~std::stoul(k, nullptr, 0) & 0xFFF);
            for (int i = 0; i < n && !Platform::stopped; i++) {
                nds->RunFrame();
                s16 b[4096 * 2]; int got;
                while ((got = nds->SPU.ReadOutput(b, 4096)) > 0) if (wav) { fwrite(b, 4, got, wav); wavn += got; }
            }
            puts(Platform::stopped ? "stopped" : "ok");
        } else if (c == "touch") { int x, y; s >> x >> y; nds->TouchScreen(x, y); puts("ok"); }
        else if (c == "untouch") { nds->ReleaseScreen(); puts("ok"); }
        else if (c == "shot") {
            std::string f; s >> f; void *t = nullptr, *b = nullptr;
            nds->GPU.GetFramebuffers(&t, &b);
            if (!t || !b) { puts("err"); fflush(stdout); continue; }
            FILE* o = fopen(f.c_str(), "wb"); fprintf(o, "P6 256 384 255\n");
            for (void* p : {t, b}) for (int i = 0; i < 256 * 192; i++) { u32 v = ((u32*)p)[i]; u8 q[3] = {(u8)(v >> 16), (u8)(v >> 8), (u8)v}; fwrite(q, 1, 3, o); }
            fclose(o); puts("ok");
        } else if (c == "peek") {
            std::string a; int n = 1; s >> a >> n; u32 ad = std::stoul(a, nullptr, 0);
            for (int i = 0; i < n; i++) { u32 v; memcpy(&v, nds->MainRAM + ((ad + i * 4) & nds->MainRAMMask), 4); printf("%08x ", v); }
            puts("");
        } else if (c == "poke") {
            std::string a, v; s >> a >> v; u32 q = std::stoul(v, nullptr, 0);
            memcpy(nds->MainRAM + (std::stoul(a, nullptr, 0) & nds->MainRAMMask), &q, 4); puts("ok");
        } else if (c == "gpu") printf("%u %u\n", nds->GPU.GPU3D.RenderNumPolygons, nds->GPU.GPU3D.NumVertices);
        else if (c == "pc") printf("%08x %08x\n", nds->ARM9.R[15], nds->ARM7.R[15]);
        else if (c == "wav") { std::string f; s >> f; wav = fopen(f.c_str(), "wb"); u8 z[44] = {}; fwrite(z, 1, 44, wav); wavn = 0; puts("ok"); }
        else if (c == "wavstop") {
            if (wav) { u32 d = wavn * 4; struct { char a[4]; u32 b; char c[8]; u32 d; u16 e, f; u32 g, h; u16 i, j; char k[4]; u32 l; } H = {{'R','I','F','F'}, d + 36, {'W','A','V','E','f','m','t',' '}, 16, 1, 2, 48000, 192000, 4, 16, {'d','a','t','a'}, d};
                fseek(wav, 0, SEEK_SET); fwrite(&H, 44, 1, wav); fclose(wav); wav = nullptr; }
            puts("ok");
        } else if (c == "quit") break; else puts("?");
        fflush(stdout);
    }
    return 0;
}
