// Verify the real shared window helper against SDL's platform capabilities.
// A hidden desktop SDL window supplies real state; only Android's documented
// missing geometry hooks are intercepted. No game assets or profiles are used.
const fs = require('node:fs');
const path = require('node:path');
const cp = require('node:child_process');
const crypto = require('node:crypto');

const sourceRoot = path.resolve(__dirname, '..');
const runtimeRoot = path.resolve(process.argv[2] || sourceRoot);
const referenceAt = process.argv.indexOf('--reference');
const reference = referenceAt < 0 ? null : process.argv[referenceAt + 1];
if (referenceAt >= 0 && !reference) throw Error('--reference needs a local Git revision');
const git = (...args) => cp.execFileSync('git', args, {cwd: sourceRoot, encoding: 'utf8', maxBuffer: 8 * 1024 * 1024}).trim();
const revision = git('rev-parse', 'HEAD');
const bin = path.join(runtimeRoot, 'native-prototype/bin');
const stem = path.join(bin, 'android-window-policy-' + revision.slice(0, 8));
const compiler = path.join(runtimeRoot, 'native-prototype/deps/llvm/llvm-mingw-20261006-ucrt-x86_64/bin/clang++.exe');
const sdl = path.join(runtimeRoot, 'native-prototype/deps/sdl/SDL3-3.4.18/x86_64-w64-mingw32');
const header = path.join(sourceRoot, 'native-prototype/training-scene.h');
const digest = file => crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex').toUpperCase();
const include = file => JSON.stringify(file.replaceAll('\\', '/'));

const fixture = file => `
#include <SDL3/SDL.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <functional>
#include <algorithm>
#include <cmath>
#include <memory>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <array>
#include <vector>
static int resizeCalls=0,aspectCalls=0,checks=0;
static bool resizeWindow(SDL_Window* window,int w,int h){++resizeCalls;
#ifdef TEST_ANDROID_WINDOW
 return SDL_SetError("That operation is not supported");
#else
 return SDL_SetWindowSize(window,w,h);
#endif
}
static bool aspectWindow(SDL_Window* window,float a,float b){++aspectCalls;
#ifdef TEST_ANDROID_WINDOW
 return SDL_SetError("That operation is not supported");
#else
 return SDL_SetWindowAspectRatio(window,a,b);
#endif
}
// SDL and the standard library have already selected the actual desktop ABI.
// Select only the game's production Android branch, without substituting it.
#ifdef TEST_ANDROID_WINDOW
#define __ANDROID__ 1
#endif
#define SDL_SetWindowSize resizeWindow
#define SDL_SetWindowAspectRatio aspectWindow
#include ${include(file)}
#undef SDL_SetWindowSize
#undef SDL_SetWindowAspectRatio
static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
int main(){SDL_Window* window=nullptr;try{
 check(SDL_Init(SDL_INIT_VIDEO),SDL_GetError());
 window=SDL_CreateWindow("Window platform regression",1000,600,SDL_WINDOW_HIDDEN);
 check(window,SDL_GetError());
 int beforeW=0,beforeH=0;check(SDL_GetWindowSize(window,&beforeW,&beforeH),"Read real hidden window size");
 const auto initialFlags=SDL_GetWindowFlags(window);
 SDL_SetError("window-policy sentinel");GameplayWindow::fit(nullptr,true);
 check(std::string(SDL_GetError())=="window-policy sentinel","Null fitting cannot mutate SDL state");
 for(bool wide:{false,true})for(bool ten:{false,true}){
  SDL_ClearError();GameplayWindow::fit(window,wide,ten);
  int w=0,h=0;check(SDL_GetWindowSize(window,&w,&h),"Read fitted native window");
#ifdef TEST_ANDROID_WINDOW
  check(!resizeCalls&&!aspectCalls,"Android never requests desktop geometry hooks");
  check(w==beforeW&&h==beforeH&&SDL_GetWindowFlags(window)==initialFlags,"Platform owns Android dimensions and window flags");
#else
  const double ratio=wide?(ten?1.6:16.0/9):4.0/3;
  check(std::abs(w-h*ratio)<=1,"Desktop fitting preserves selected original aspect");
#endif
 }
 // The actual host method reached by the old pause fullscreen checkbox.
 TrainingSceneHost host;host.window=window;host.fullscreen=true;host.widescreen=true;
 int notices=0;host.fullscreenChanged=[&](bool state){check(!state,"Host publishes requested style");++notices;};
 host.toggleFullscreen();check(!host.fullscreen&&notices==1,"Real host fullscreen path completes once");
#ifdef TEST_ANDROID_WINDOW
 int w=0,h=0;check(SDL_GetWindowSize(window,&w,&h)&&w==beforeW&&h==beforeH,"Fullscreen callback retains Android platform geometry");
 check(!resizeCalls&&!aspectCalls,"Supported fullscreen path never falls into unavailable resize");
#else
 check(resizeCalls>=5&&aspectCalls>=5,"Desktop direct and host paths still perform real fitting");
#endif
 SDL_Event key{};key.type=SDL_EVENT_KEY_DOWN;key.key.key=SDLK_F11;
 check(GameplayWindow::fullscreenKey(key),"Supported fullscreen shortcut remains available");
 SDL_DestroyWindow(window);SDL_Quit();std::cout<<checks<<" window platform checks passed resize="<<resizeCalls<<" aspect="<<aspectCalls<<"\\n";return 0;
 }catch(const std::exception& error){std::cerr<<error.what()<<" resize="<<resizeCalls<<" aspect="<<aspectCalls<<"\\n";if(window)SDL_DestroyWindow(window);SDL_Quit();return 1;}}
`;

const cases = [];
if (reference) {
 const oldHeader = stem + '-reference.h';
 fs.writeFileSync(oldHeader, git('show', reference + ':native-prototype/training-scene.h') + '\n');
 cases.push({name: 'reference-android', header: oldHeader, android: true, expectFailure: true, reference});
}
cases.push({name: 'android', header, android: true}, {name: 'desktop', header, android: false});
const report = {revision, headerSha256: digest(header), reference, coverage: 'Actual shared fit/apply/host methods, hidden SDL window; Android missing geometry hooks, desktop actual geometry', results: []};
for (const test of cases) {
 const file = stem + '-' + test.name + '.cpp', exe = stem + '-' + test.name + '.exe';
 fs.writeFileSync(file, fixture(test.header));
 const compile = cp.spawnSync(compiler, ['-std=c++17', '-O0', '-I', path.join(sdl, 'include'), '-I', path.join(sourceRoot, 'native-prototype'), ...(test.android ? ['-DTEST_ANDROID_WINDOW'] : []), file, '-L', path.join(sdl, 'lib'), '-lSDL3', '-o', exe], {encoding: 'utf8', timeout: 60000});
 fs.writeFileSync(stem + '-' + test.name + '-compile.log', (compile.stdout || '') + (compile.stderr || ''));
 if (compile.status !== 0) throw Error(test.name + ' compilation failed; see ' + stem + '-' + test.name + '-compile.log');
 const run = cp.spawnSync(exe, [], {cwd: path.join(runtimeRoot, 'native-prototype'), encoding: 'utf8', timeout: 15000, env: {...process.env, SDL_VIDEODRIVER: 'windows', SDL_AUDIODRIVER: 'dummy'}});
 fs.writeFileSync(stem + '-' + test.name + '-run.log', (run.stdout || '') + (run.stderr || ''));
 const passed = test.expectFailure ? run.status === 1 && /That operation is not supported resize=1 aspect=0/.test(run.stderr || '') : run.status === 0;
 const result = {name: test.name, reference: test.reference, exitCode: run.status, expectedFailure: !!test.expectFailure, passed, output: ((run.stdout || '') + (run.stderr || '')).trim(), executableSha256: digest(exe)};
 report.results.push(result);console.log(JSON.stringify(result));
}
report.passed = report.results.every(test => test.passed);
fs.writeFileSync(stem + '-results.json', JSON.stringify(report, null, 2) + '\n');
if (!report.passed) process.exitCode = 1;
