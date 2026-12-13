// Focus-isolated Android diagnostics, adapted from the Dead Space display runner.
// Build BackgroundDisplay.java with the platform JAR and D8; supply the official
// scrcpy-server for its shell display context. No physical display/settings changes.
const fs = require('fs'), path = require('path'), cp = require('child_process');
const readline = require('readline'), assert = require('assert');
const pkg = 'org.tanktics.prototype';

async function main() {
  const args = process.argv.slice(2), options = {};
  if (args.includes('--help')) {
    console.log('node scripts/android-background-display.cjs --adb PATH --serial DEVICE --helper JAR --scrcpy-server FILE --state-out JSON [--width 3120 --height 1440 --density 560 --max-seconds 300]');
    console.log('Commands on stdin: launch, capture, stop. Input remains scoped to the virtual display.');
    return;
  }
  for (let i = 0; i < args.length; i += 2) {
    assert(args[i].startsWith('--') && args[i + 1], 'Expected named argument/value');
    options[args[i].slice(2)] = args[i + 1];
  }
  for (const key of ['adb', 'serial', 'helper', 'scrcpy-server', 'state-out']) assert(options[key], 'Missing ' + key);
  assert(/^[a-zA-Z0-9_.:-]+$/.test(options.serial), 'Invalid device identifier');
  const width = Number(options.width || 3120), height = Number(options.height || 1440);
  const density = Number(options.density || 560), seconds = Number(options['max-seconds'] || 300);
  assert([width, height, density, seconds].every(Number.isInteger));
  assert(width >= 640 && width <= 4096 && height >= 480 && height <= 4096);
  assert(density >= 120 && density <= 1000 && seconds >= 10 && seconds <= 600);
  const adb = fs.realpathSync(options.adb), statePath = path.resolve(options['state-out']);
  const run = (...a) => cp.execFileSync(adb, ['-s', options.serial, ...a], { windowsHide: true, timeout: 15000, maxBuffer: 16 * 1024 * 1024 }).toString();
  const shell = command => run('shell', command);
  const focused = () => {
    const ids = [...shell('dumpsys window').matchAll(/mTopFocusedDisplayId\s*=\s*(\d+)/g)].map(m => Number(m[1]));
    return ids.length === 1 && ids[0] === 0;
  };
  assert(focused(), 'Physical display must retain global focus');
  assert(!shell('pidof ' + pkg + ' || true').trim(), 'A Tanktics session is already running; leave it intact');
  const prefix = '/data/local/tmp/tanktics-display-' + Date.now();
  const files = [[fs.realpathSync(options.helper), prefix + '.jar'], [fs.realpathSync(options['scrcpy-server']), prefix + '-support.jar']];
  fs.mkdirSync(path.dirname(statePath), { recursive: true });
  let helper, display, timer, lines, captures = 0, failure;
  const state = status => fs.writeFileSync(statePath, JSON.stringify({ status, display, prefix, width, height, density, physicalFocus: 0, captures }, null, 2));
  try {
    for (const [local, remote] of files) run('push', local, remote);
    helper = cp.spawn(adb, ['-s', options.serial, 'shell', '-T', 'CLASSPATH=' + files.map(f => f[1]).join(':') + ' app_process / tanktics.diagnostics.BackgroundDisplay ' + prefix + ' ' + width + ' ' + height + ' ' + density], { windowsHide: true, stdio: ['pipe', 'pipe', 'pipe'] });
    helper.stderr.on('data', data => process.stderr.write(data));
    display = await new Promise((resolve, reject) => {
      const timeout = setTimeout(() => reject(Error('Display readiness timed out')), 15000);
      const reader = readline.createInterface({ input: helper.stdout });
      helper.once('error', reject);
      helper.once('exit', code => { clearTimeout(timeout); reject(Error('Display helper exited ' + code)); });
      reader.on('line', line => {
        const match = /^TANKTICS_BACKGROUND_DISPLAY ([1-9]\d*)$/.exec(line);
        if (match) { clearTimeout(timeout); resolve(Number(match[1])); }
        else console.log('helper: ' + line);
      });
    });
    assert(focused(), 'Display creation changed physical focus');
    state('ready');
    console.log('READY virtual display ' + display + '; physical display 0 retains focus');
    const ownActivity = () => {
      const activities = shell('dumpsys activity activities');
      const section = activities.split('Display #' + display + ' ')[1]?.split(/\nDisplay #/)[0];
      return section && section.includes(pkg + '/.TankticsActivity');
    };
    await new Promise((resolve, reject) => {
      timer = setTimeout(resolve, seconds * 1000);
      lines = readline.createInterface({ input: process.stdin });
      let commands = Promise.resolve();
      lines.on('line', command => {
        commands = commands.then(async () => {
          if (command.trim() === 'stop') { resolve(); return; }
          assert(focused(), 'Physical focus changed; stop this check');
          if (command.trim() === 'launch') {
            console.log(shell('am start --display ' + display + ' -n ' + pkg + '/.TankticsActivity').trim());
            assert(ownActivity(), 'Tanktics was not assigned to the virtual display');
            assert(focused(), 'Launch changed physical focus');
            state('running');
          } else if (command.trim() === 'capture') {
            assert(ownActivity(), 'Capture requires Tanktics on the isolated display');
            shell('rm -f ' + prefix + '.png');
            shell('touch ' + prefix + '.request');
            let ready = false;
            for (let i = 0; i < 50; i++) {
              if (shell('if [ -f ' + prefix + '.png ]; then echo ready; fi').trim() === 'ready') { ready = true; break; }
              await new Promise(r => setTimeout(r, 100));
            }
            assert(ready, 'Virtual frame capture timed out');
            const file = path.join(path.dirname(statePath), 'frame-' + (++captures) + '.png');
            run('pull', prefix + '.png', file);
            state('running'); console.log('CAPTURE ' + file);
          } else throw Error('Expected launch, capture or stop');
        }).catch(reject);
      });
      lines.once('close', resolve);
    });
    assert(focused(), 'Physical focus changed during the check');
  } catch (error) { failure = error; }
  finally {
    clearTimeout(timer); lines?.close();
    if (helper && helper.exitCode === null) {
      const closed = new Promise(resolve => helper.once('exit', resolve));
      helper.stdin.end();
      const timeout = setTimeout(() => helper.kill(), 8000);
      await closed; clearTimeout(timeout);
    }
    shell('rm -f ' + [...files.map(f => f[1]), ...['.request', '.png', '.png.partial'].map(ext => prefix + ext)].join(' '));
    state(failure ? 'failed' : 'closed');
    console.log('CLOSED virtual display; helper files removed');
  }
  if (failure) throw failure;
}
main().catch(error => { console.error(error); process.exitCode = 1; });
