# SPDX-License-Identifier: MPL-2.0
"""One self-contained install page: python3 make_installer.py app/build/vassel-0.1.fwsc 0.1 OUT.html"""
import base64, json, sys
from pathlib import Path
sys.path.insert(0, "base/tools")
import make_site as m
from build import read_conf
pkg, ver, out = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
raw = pkg.read_bytes(); conf = read_conf(Path("app/fm1.toml").resolve()); web = Path("base/web")
html = (web / "installer.html").read_text(encoding="utf-8")
lib = "\n".join(m.strip_module((web / f).read_text(encoding="utf-8")) for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
meta = json.dumps({"version": ver, "product": m.product_of(raw), "backup": False, "res": None, "boot": None,
                   "pkg": "data:application/octet-stream;base64," + base64.b64encode(raw).decode()})


def patch(text, old, new):
    assert text.count(old) == 1, (text.count(old), old)
    return text.replace(old, new)


# The FM-1 restarts as another USB device for the second half of an install. On Windows the browser can keep the MIDI list
# it had before, and never show it to this page: only a new page gets a new list. So the page opens itself again and goes on
# where it was (#resume=N), instead of asking the user to refresh and press Install a second time.
lib = patch(lib, "this.waitFor(IS_OTA, 30000)", "this.waitFor(IS_OTA, 10000)")
lib = patch(lib, """    await sleep(3000);
    const back = await this.waitFor((id) => !IS_OTA(id), 40000);
    if (!back) throw fail("noreturn", "the device did not come back: power-cycle it");
    await this.settle(back, product);
    if (!sameId(back.id.text, product)) throw fail("mismatch", `installed,""", """    await sleep(3000);
    const back = await this.waitFor((id) => !IS_OTA(id), 12000);
    if (!back) throw fail("noreturn", "the device did not come back: power-cycle it");
    await this.settle(back, product);
    if (!sameId(back.id.text, product)) throw fail("mismatch", `installed,""")
i = lib.index("async resume(image, onStep, product)")
lib = lib[:i] + lib[i:].replace("this.waitFor((id) => !IS_OTA(id), 40000)", "this.waitFor((id) => !IS_OTA(id), 12000)", 1)
html = patch(html, '    start: "Starting", verify', """    again: "The FM-1 has changed to its next step. This page opens itself again to find it; leave everything as it is.",
    replug: "Still looking for the FM-1. Unplug its USB cable and plug it in again. This page goes on by itself: there is nothing to press.",
    notyet: "The FM-1 is running, but not this version yet. Press Install.",
    start: "Starting", verify""")
html = patch(html, "async function run(img, product, isStock, sha256) {", """const RESUME = Number((/^#resume=(\\d+)$/.exec(location.hash) || [])[1] || 0);
if (RESUME) history.replaceState(null, "", location.pathname + location.search);
const TRIES = 20, ASK_REPLUG = 4;
let tries = RESUME;
function again() {
  if (tries >= TRIES) return false;
  sayK("again");
  writing = false;
  location.hash = "resume=" + (tries + 1);
  location.reload();
  return true;
}
/* the page again, after the FM-1 changed its USB device: find it and go on. Nothing is written unless it waits in update mode */
async function carryOn() {
  $("go").disabled = true;
  sayK(tries >= ASK_REPLUG ? "replug" : "again");
  await sleep(1500);                              /* (the page before has let the MIDI list go) */
  let midi;
  try { midi = await navigator.requestMIDIAccess({ sysex: true }); }
  catch (e) { sayK("denied"); $("go").disabled = false; return; }
  const up = updater(midi, log), end = Date.now() + 9000;
  do {
    const dev = await up.find();
    if (dev) {
      dev.link.close();
      if (IS_OTA(dev.id)) { await run(image, meta.product, false, undefined, true); return; }
      await up.settle(dev, meta.product, 5000);
      $("go").disabled = false;
      if (sameId(dev.id.text, meta.product)) { $("bar").value = 100; sayK("done"); }
      else sayK("notyet");
      return;
    }
    await sleep(700);
  } while (Date.now() < end);
  if (!again()) { sayK("noloader"); $("go").disabled = false; }
}

async function run(img, product, isStock, sha256, resumed) {""")
html = patch(html, "  if (!(await confirmed(withBoot))) return;\n", "  if (!resumed) { tries = 0; if (!(await confirmed(withBoot))) return; }\n")
html = patch(html, '      if (k === "loader") sayK("loader");\n', '      if (k === "loader") { sayK("loader"); second = true; }\n')
html = patch(html, '      if (k === "reboot") sayK("reboot");\n', '      if (k === "reboot") { sayK("reboot"); tries = 0; }\n')
html = patch(html, "  let installed = false, up = null;\n", "  let installed = false, up = null, second = !!resumed;   /* second: the running firmware has handed over to the loader */\n")
html = patch(html, "      ota.link.close();\n      const done = await up.resume(img, step, product);\n",
             "      ota.link.close();\n      second = true;\n      const done = await up.resume(img, step, product);\n      if (!done && !isStock && again()) return;\n")
html = patch(html, "    if (isStock && e && e.code === \"mismatch\")", "    if (!isStock && second && e && [\"noloader\", \"noreturn\", \"lost\", \"stopped\"].includes(e.code) && again()) return;\n    if (isStock && e && e.code === \"mismatch\")")
html = patch(html, '    $("go").disabled = false;\n  } catch (e) { sayK("loadfail", e.message); }', '    $("go").disabled = false;\n    if (RESUME) { carryOn(); return; }\n  } catch (e) { sayK("loadfail", e.message); }')
repo = conf["repo"]
for k, v in (("RES", ""), ("RES_JA", ""), ("NAME", "VASSEL"), ("REPO", repo), ("REPO_SHORT", repo.split("//")[1]),
             ("LICENSE", conf["licence"]), ("CREDITS", " " + conf["credits"])):
    html = html.replace("{{" + k + "}}", v)
# VASSEL look: the website's colours and lettering. Only styles: nothing in how it installs changes
html = patch(html, "</style>", """
  @font-face { font-family: osifont; src: url(../osifont.woff2) format("woff2"); font-display: swap; }
  :root, :root:not([data-theme="light"]), :root[data-theme="dark"] { --bg: #000d14; --fg: #f5f7fa; --dim: #a9d3d8; --accent: #f6d400; --on-accent: #1b1a00; --bad: #ff9d8a; --focus: #f5f7fa; color-scheme: dark; }
  body { font: 19px/1.5 osifont, "Share Tech", "DIN Alternate", sans-serif; background: #000d14 url(../art/siren.webp) 50% 0 / cover no-repeat fixed; }
  main, footer { box-sizing: border-box; max-width: 640px; padding-left: 28px; padding-right: 28px; background: #000d14e0; }
  h1 { font-size: clamp(38px, 7vw, 56px); font-weight: 400; line-height: 1.1; } h2 { font-size: 27px; font-weight: 400; }
  .small, .lang { font-size: 17px; } button, dialog, .backup { border-radius: 0; } button { min-height: 48px; font-size: 20px; }
  .backup { background: #05263a; } .backup strong, #alert { font-weight: 400; } dialog { background: #05263a; }
</style>""")
out.write_text(html.replace("/*LIB*/", lib).replace("/*META*/", meta).replace("/*APP*/", "null"), encoding="utf-8")
