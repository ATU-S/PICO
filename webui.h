#pragma once
// PICO dashboard page (served from flash; data comes from /api/s and the POST endpoints in PICO.ino)

const char DASH_PAGE[] PROGMEM = R"rawliteral(<!doctype html><html lang=en><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name=color-scheme content=dark><meta name=theme-color content=#0c0f14>
<title>PICO</title>
<style>
:root{--bg:#0c0f14;--card:#151a22;--c2:#1d2430;--line:#262e3a;--tx:#e8edf3;--mut:#8b97a7;--ac:#ffd166;--ok:#4ade80;--bad:#f87171}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{color-scheme:dark;scroll-behavior:smooth}
body{margin:0 auto;max-width:600px;padding:calc(14px + env(safe-area-inset-top)) 14px calc(90px + env(safe-area-inset-bottom));background:var(--bg);color:var(--tx);font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
:focus-visible{outline:2px solid var(--ac);outline-offset:3px}
@media(hover:hover){button:not(:disabled):hover{border-color:var(--ac);filter:brightness(1.08)}}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{scroll-behavior:auto!important;animation-duration:.01ms!important;animation-iteration-count:1!important;transition-duration:.01ms!important}}
.top{display:flex;align-items:center;gap:12px;margin:2px 0 14px}
.top h1{font-size:22px;margin:0;letter-spacing:.04em}
.eyes{display:flex;gap:5px}.eyes i{width:11px;height:18px;border-radius:5px;background:var(--ac);animation:bl 5s infinite}
@keyframes bl{0%,94%,100%{transform:scaleY(1)}97%{transform:scaleY(.1)}}
.pill{margin-left:auto;font-size:12px;padding:4px 10px;border-radius:99px;background:#2a1b1b;color:var(--bad)}
.pill.on{background:#10261a;color:var(--ok)}
.hero{display:flex;align-items:flex-end;justify-content:space-between;padding:16px;background:var(--card);border:1px solid var(--line);border-radius:16px;margin-bottom:12px}
.hero b{font-size:44px;line-height:1;font-weight:600;letter-spacing:.02em}
.hero span{color:var(--mut);font-size:14px}
.warn{background:#2b2108;color:var(--ac);border-radius:12px;padding:10px 14px;margin:0 0 12px;font-size:14px;display:none}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;margin:0 0 12px;overflow:hidden;box-shadow:0 5px 18px #0002}
.card>h2,.card>summary{margin:0;padding:14px 16px;font-size:12px;letter-spacing:.1em;text-transform:uppercase;color:var(--mut);font-weight:600;display:flex;justify-content:space-between;align-items:center;list-style:none;cursor:pointer}
summary::-webkit-details-marker{display:none}
details>summary::after{content:'+';font-size:20px;line-height:1}
details[open]>summary::after{content:'\2212'}
.in{padding:0 16px 16px}
.in>*+*{margin-top:10px}
.row{display:flex;gap:8px;align-items:center}.row>*{flex:1}
.row>.s{flex:none}
.g4{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}
.g3{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
label.f{display:block;font-size:13px;color:var(--mut)}
label.f>*{margin-top:4px}
.val{float:right;color:var(--tx)}
button{font:inherit;min-height:44px;touch-action:manipulation;border:1px solid var(--line);background:var(--c2);color:var(--tx);border-radius:12px;padding:0 14px;cursor:pointer}
button:active{transform:scale(.97)}
button.pri{background:var(--ac);color:#241a00;border-color:transparent;font-weight:600}
button.bad{color:var(--bad)}
button.on{outline:2px solid var(--ac);outline-offset:-2px}
button:disabled{opacity:.5}
input:not([type=range]):not([type=checkbox]),select,textarea{width:100%;min-height:44px;background:#0f131a;border:1px solid var(--line);border-radius:12px;color:var(--tx);padding:10px 12px;font:inherit}
input[type=range]{width:100%;height:32px;accent-color:var(--ac)}
textarea{resize:none;min-height:70px}
.chip{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;padding:10px 0;font-size:12px;color:var(--mut)}
.chip b{font:600 14px ui-monospace,Menlo,Consolas,monospace;color:var(--tx)}
.sw{display:flex;align-items:center;justify-content:space-between;min-height:44px}
.sw input{appearance:none;-webkit-appearance:none;width:48px;height:28px;border-radius:99px;background:#2a323f;position:relative;transition:.2s;flex:none;margin:0}
.sw input::after{content:'';position:absolute;top:3px;left:3px;width:22px;height:22px;border-radius:50%;background:#fff;transition:.2s}
.sw input:checked{background:var(--ac)}
.sw input:checked::after{transform:translateX(20px);background:#241a00}
.m{display:grid;grid-template-columns:78px 1fr;gap:4px 10px;align-items:center;font-size:13px;color:var(--mut)}
.m i{display:block;height:8px;border-radius:5px;background:#0f131a;overflow:hidden}
.m i s{display:block;height:100%;background:var(--ac);border-radius:5px;transition:width .4s}
.big{font-size:40px;font-weight:600;text-align:center;min-height:52px;line-height:52px}
.mut{color:var(--mut);font-size:13px}
.note{display:flex;flex-wrap:wrap;align-items:center;gap:8px;padding:8px 0;border-top:1px solid var(--line)}
.note:first-child{border-top:0}
.note span{flex:1;min-width:0;overflow-wrap:anywhere}
.note button{min-height:38px;padding:0 12px;flex:none}
.mir{width:100%;height:auto;display:block;image-rendering:pixelated;border-radius:10px;background:#05080c;border:1px solid var(--line)}#qrPreview{width:180px;height:180px;display:none;margin:10px auto;background:#fff;border-radius:8px;image-rendering:pixelated}
.pxgrid{display:grid;grid-template-columns:repeat(16,1fr);gap:2px;max-width:440px;margin:auto}.px{aspect-ratio:1;border:1px solid #394354;border-radius:3px;background:#080b10;min-height:14px;padding:0}.px.on{background:var(--ac);border-color:var(--ac)}
.progress{height:12px;background:#0b0e13;border-radius:20px;overflow:hidden;border:1px solid var(--line)}.progress s{display:block;height:100%;width:0;background:var(--ok);transition:width .15s}
.hero .petbadge{width:70px;height:70px;border-radius:22px;background:linear-gradient(145deg,#283241,#10151d);display:grid;place-items:center;font-size:35px;border:1px solid #394354;animation:float 3s ease-in-out infinite}@keyframes float{0%,100%{transform:translateY(0)}50%{transform:translateY(-4px)}}
.c{text-align:center}
.seg3{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
#toast{position:fixed;left:50%;bottom:22px;transform:translate(-50%,30px);background:#10261a;color:var(--ok);padding:10px 18px;border-radius:99px;opacity:0;transition:.25s;pointer-events:none;font-size:14px;z-index:9}
#toast.show{opacity:1;transform:translate(-50%,0)}
#toast.bad{background:#2a1b1b;color:var(--bad)}
</style></head><body>
<div class=top><div class=eyes><i></i><i></i></div><h1 id=nm>PICO</h1><span class=pill id=pill>...</span></div>
<div class=hero><div><b id=clk>--:--</b><br><span id=dt>clock not set</span></div><div class=petbadge id=petbadge aria-label="PICO pet">◉‿◉</div><div style="text-align:right"><span>Now showing</span><br><b style="font-size:18px" id=scr>-</b></div></div>
<div class=warn id=warn>The clock is not set. Tap "Set time from this phone" under Clock.</div>

<details class=card open id=mir><summary>Live screen</summary><div class=in>
<canvas class=mir id=cv width=128 height=64></canvas>
<div class=mut>What PICO's display shows right now. It refreshes while this card is open.</div>
</div></details>

<details class=card open><summary>Face</summary><div class=in>
<div class=g4 id=faces></div>
<div class=row><span class=mut id=holdTxt>Tap a face to set it. It stays until released.</span><button class=s id=release>Release</button></div>
</div></details>

<details class=card open><summary>Message</summary><div class=in>
<textarea id=txt maxlength=60 placeholder="What should PICO say?"></textarea>
<div class=row><select id=semo></select><select id=sms><option value=5>5 s<option value=8 selected>8 s<option value=15>15 s<option value=30>30 s<option value=60>1 min</select></div>
<button class=pri id=send style="width:100%">Send to screen</button>
</div></details>

<details class=card open><summary>Brightness</summary><div class=in>
<label class=f>Screen<span class=val id=briV></span><input type=range id=bri min=0 max=100 data-u=%></label>
<label class=sw>Auto-dim at night<input type=checkbox id=dimEn></label>
<div class=row><label class=f>From<input type=time id=dimFrom></label><label class=f>To<input type=time id=dimTo></label></div>
<label class=f>Dim level<span class=val id=dimLvlV></span><input type=range id=dimLvl min=0 max=100 data-u=%></label>
<button id=dimSave style="width:100%">Save schedule</button>
<div class=mut>Needs the clock to be set. The brightness is kept after a restart.</div>
</div></details>

<details class=card><summary>Face style</summary><div class=in>
<div class=mut>Eye shape</div>
<div class=seg3><button data-c=fsh data-v=0>Round</button><button data-c=fsh data-v=1>Square</button><button data-c=fsh data-v=2>Pill</button></div>
<label class=f>Eye size<span class=val></span><input type=range data-c=fsz min=70 max=120 data-u=%></label>
<label class=sw>Eyebrows<input type=checkbox data-c=fbr></label>
<label class=sw>Mouth<input type=checkbox data-c=fmo></label>
<label class=sw>Cheeks<input type=checkbox data-c=fch></label>
<label class=sw>Sparkles, hearts and drops<input type=checkbox data-c=fpt></label>
<label class=sw>Look around<input type=checkbox data-c=flk></label>
<label class=sw>Eye glint<input type=checkbox data-c=fgl></label>
</div></details>

<details class=card><summary>Preferences</summary><div class=in>
<label class=sw>Invert display<input type=checkbox data-c=inv></label>
<label class=sw>12-hour clock<input type=checkbox data-c=c12></label>
<div class=mut>Game difficulty (Snake speed, Pong opponent)</div>
<div class=seg3><button data-c=gl data-v=0>Easy</button><button data-c=gl data-v=1>Normal</button><button data-c=gl data-v=2>Hard</button></div>
<label class=f>Emotion show: seconds per face<span class=val></span><input type=range data-c=shs min=1 max=30 data-u=" s"></label>
</div></details>

<details class=card open><summary>Emotion show</summary><div class=in>
<div class=row><button class=pri id=shGo>Start</button><button id=shNext>Next</button></div>
<div class=row><button id=shRand>Random order</button><button id=shPause>Pause</button></div>
<div class=mut id=shTxt></div>
</div></details>

<details class=card open><summary>Random</summary><div class=in>
<div class=g4><button data-s=2>Coin</button><button data-s=6>d6</button><button data-s=20>d20</button><button data-s=100>d100</button></div>
<div class=row><input type=number id=rn min=2 max=100 placeholder="Custom sides (2-100)"><button class=s id=rgo>Roll</button></div>
<div class=big id=rres>-</div>
</div></details>

<details class=card open><summary>Desk utilities</summary><div class=in>
<div class=mut>Calendar, exam countdown, QR display and your OLED home rotation.</div>
<div class=row><label class=f>Custom text board<textarea id=boardText maxlength=64 placeholder="Message to show on PICO"></textarea></label></div>
<button class=pri id=boardSend style="width:100%">Send text to OLED</button>
<hr style="border:0;border-top:1px solid var(--line)">
<label class=f>Exam name<input id=examName maxlength=16 placeholder="e.g. Data Structures"></label>
<label class=f>Exam date<input id=examDate type=date></label>
<button id=examSave style="width:100%">Save exam countdown</button>
<div class=big id=examLeft style="font-size:26px">No exam set</div>
<hr style="border:0;border-top:1px solid var(--line)">
<label class=f>QR text or URL<input id=qrText maxlength=52 placeholder="https://example.com"></label>
<button class=pri id=qrShow style="width:100%">Generate QR code</button><canvas id=qrPreview width=180 height=180 aria-label="Generated QR code preview"></canvas>
<div class=mut>QR is rendered on the 128×64 OLED. Firmware uses QR version 3, low error correction; keep content short (up to 52 characters).</div>
<hr style="border:0;border-top:1px solid var(--line)">
<div class=mut>Home screen rotation. Choose the widgets PICO cycles through while idle.</div>
<label class=sw>Pet face<input type=checkbox id=hw0 checked></label>
<label class=sw>Clock<input type=checkbox id=hw1 checked></label>
<label class=sw>System status<input type=checkbox id=hw2 checked></label>
<label class=sw>Exam countdown<input type=checkbox id=hw3 checked></label>
<label class=f>Rotation interval <span class=val id=homeSecsV>8 s</span><input type=range id=homeSecs min=3 max=60 value=8 data-u=" s"></label>
<button id=homeSave style="width:100%">Save home rotation</button>
</div></details>

<details class=card open><summary>Calendar — monthly view</summary><div class=in>
<div class=row><button id=calPrev>Previous</button><b class=c id=calTitle></b><button id=calNext>Next</button></div>
<div id=calGrid style="display:grid;grid-template-columns:repeat(7,1fr);gap:4px;text-align:center"></div>
<div class=mut>Monthly calendar only. No event storage or scheduling in this version.</div>
</div></details>

<details class=card open><summary>Countdown</summary><div class=in>
<div class=big id=cdl style="font-size:30px"></div>
<label class=f>Label<input id=cdn maxlength=12></label>
<label class=f>Date<input type=date id=cdd></label>
<div class=row><button class=pri id=cdSave>Save</button><button class=bad id=cdClr>Clear</button></div>
</div></details>

<details class=card open><summary>Animation Studio</summary><div class=in>
<div class=mut>Draw 16 × 8 pixel frames. Up to four frames are stored on PICO's LittleFS and played on its OLED.</div>
<div class=row><button id=afPrev>Previous frame</button><span class=chip><b id=afLabel>Frame 1 / 1</b></span><button id=afNext>Next frame</button></div>
<div class=pxgrid id=pxgrid aria-label="16 by 8 pixel editor"></div>
<div class=row><button id=afAdd>Add frame</button><button id=afDup>Duplicate</button><button class=bad id=afDel>Delete</button></div>
<div class=row><button id=afClear>Clear frame</button><label class=f>Playback speed<select id=afSpeed><option value=350>Slow</option><option value=220 selected>Normal</option><option value=100>Fast</option></select></label></div>
<div class=row><button class=pri id=afSave>Save to PICO</button><button id=afPlay>Play on OLED</button></div>
<div class=mut id=afStatus>Editor ready. Saving stores the animation in PICO's flash.</div>
</div></details>

<details class="card" open><summary>Games — Tic-tac-toe &amp; Dodge</summary><div class=in>
<div class=row><button class=pri id=tttStart>Play Tic-tac-toe</button><button class=pri id=dodgeStart>Play Dodge</button></div>
<div class=mut id=gameInfo>Choose a game to begin. Controls also work on PICO's buttons.</div>
<div class=g3><button data-g=ttt data-a=left>TTT ◀</button><button data-g=ttt data-a=move>Place X</button><button data-g=ttt data-a=right>TTT ▶</button></div>
<div class=g3><button data-g=ttt data-a=up>TTT ▲</button><button data-g=ttt data-a=down>TTT ▼</button><button data-g=ttt data-a=back>Exit game</button></div>
<div class=g3><button data-g=dodge data-a=left>Dodge ◀</button><button data-g=dodge data-a=retry>Retry</button><button data-g=dodge data-a=right>Dodge ▶</button></div><button data-g=dodge data-a=back style="width:100%">Exit Dodge</button>
<div class=mut>On-device Tic-tac-toe: B1/B2 move through cells, B3 places X. Dodge: B1/B2 move left/right, B3 retries after a crash. B4 exits.</div>
</div></details>
<details class=card open><summary>Remote</summary><div class=in>
<div class=mut>Buttons act like the four on PICO. Games must be played on the device.</div>
<div class=g4 id=keys><button data-k=0>B1</button><button data-k=1>B2</button><button data-k=2>B3</button><button data-k=3>B4</button></div>
<button id=home style="width:100%">Go to home screen</button>
<div class=mut>Open a menu item on PICO</div>
<div class=g3 id=menu></div>
</div></details>

<details class=card><summary>Pomodoro</summary><div class=in>
<div class=big id=poT>25:00</div><div class="mut c" id=poM></div>
<div class=g3><button class=pri id=poGo>Start</button><button id=poRst>Reset</button><button id=poMode>Work / Break</button></div>
<div class=row><label class=f>Work (min)<input type=number data-c=pmw min=1 max=120 inputmode=numeric></label><label class=f>Break (min)<input type=number data-c=pmb min=1 max=60 inputmode=numeric></label></div>
<button id=poOpen style="width:100%">Show on PICO</button>
</div></details>

<details class=card><summary>Stopwatch</summary><div class=in>
<div class=big id=swT>00:00.00</div><div class="mut c" id=swL></div>
<div class=row><button class=pri id=swGo>Start</button><button id=swLap>Lap / Reset</button></div>
<button id=swOpen style="width:100%">Show on PICO</button>
</div></details>

<details class=card open><summary>Notes &amp; reminders</summary><div class=in>
<div class=mut>Notes can be opened manually on PICO or displayed automatically at the scheduled time. Unacknowledged reminders return until you acknowledge them.</div>
<div id=notes></div>
<label class=f>Note / reminder text<input id=ntx maxlength=32 placeholder="e.g. Take your project file"></label>
<div class=row><label class=f>Time<input type=time id=ntm value=08:00></label><label class=f>Priority<select id=npri><option value=0>Normal</option><option value=1 selected>Important</option><option value=2>Urgent</option></select></label></div>
<div class=row><label class=f>Repeat if not acknowledged<select id=nrep><option value=1>1 minute</option><option value=5 selected>5 minutes</option><option value=10>10 minutes</option><option value=15>15 minutes</option><option value=30>30 minutes</option><option value=60>60 minutes</option></select></label><label class=sw>Daily reminder<input type=checkbox id=ndaily checked></label></div>
<label class=sw>Automatic notification<input type=checkbox id=nauto checked></label>
<button class=pri id=nadd style="width:100%">Save note / reminder</button>
</div></details>

<details class=card open><summary>Cat mode</summary><div class=in>
<div class=row><div><b id=catMoodNow>Curious</b><div class=mut>Current mood</div></div><span class=chip><b id=chaosState>Normal</b><span>Behaviour</span></span></div>
<label class=sw>Cat personality enabled<input type=checkbox id=catOn checked></label>
<label class=sw>Automatic sleep schedule<input type=checkbox id=catSchedule checked></label>
<div class=row><label class=f>Bedtime<input type=time id=catBed value=22:00></label><label class=f>Wake-up<input type=time id=catWake value=07:00></label></div>
<label class=f>Try a mood<select id=catMoodPick></select></label>
<button class=pri id=catSave style="width:100%">Save cat settings</button>
<div class=mut>Random cat actions occur every 10–30 seconds while PICO is on its home screen. Hold all four physical buttons together for about one second to activate 30-second CHAOS MODE. Scheduled sleep requires the clock to be set.</div>
</div></details>

<details class=card><summary>Personality</summary><div class=in>
<label class=f>Name<input id=name maxlength=12></label>
<label class=f>Sarcasm<span class=val id=sarV></span><input type=range id=sar min=0 max=100></label>
<label class=f>Mischief<span class=val id=misV></span><input type=range id=mis min=0 max=100></label>
<label class=f>Interaction frequency<span class=val id=frqV></span><input type=range id=frq min=1 max=100></label>
<button class=pri id=psave style="width:100%">Save</button>
<div class=m id=meters></div>
<label class=sw>Adaptive personality<input type=checkbox id=adaptOn checked></label>
<label class=f>Adaptation strength <span class=val id=adaptV>5</span><input type=range id=adaptStrength min=1 max=10 value=5></label>
<div class=mut>Personality traits adjust gradually from aggregate interactions and game outcomes. No chronological interaction history is stored.</div>
<button id=adaptSave class=pri style="width:100%">Save adaptation settings</button>
</div></details>

<details class=card><summary>Power and sleep</summary><div class=in>
<label class=sw>Power-saving nap<input type=checkbox data-c=nap></label>
<label class=f>Fall asleep after being idle<span class=val></span><input type=range data-c=idl min=30 max=1800 step=30 data-u=" s"></label>
<label class=f>Screen off after falling asleep<span class=val></span><input type=range data-c=nps min=3 max=120 data-u=" s"></label>
<label class=f>Wake-up check interval<span class=val></span><input type=range data-c=nsl min=5 max=120 data-u=" s"></label>
<label class=f>Deep sleep after<span class=val></span><input type=range data-c=dpm min=0 max=240 step=5 data-u=" min"></label>
<div class=mut>Deep sleep 0 = never. It wakes with the RST button, or before the next notification if D0 is wired to RST.</div>
<div class=seg3><button id=pSleep>Sleep now</button><button id=pWake>Wake up</button><button id=pLed>Blink LED</button></div>
</div></details>

<details class=card><summary>Clock, Wi-Fi and time zone</summary><div class=in>
<button id=tset style="width:100%">Set time from this phone</button>
<label class=f>Home Wi-Fi name (for time sync at boot)<input id=ssid maxlength=32 autocapitalize=off autocomplete=off></label>
<label class=f>Wi-Fi password<input type=password id=pass maxlength=64 autocomplete=new-password></label>
<label class=f>Time zone<select id=tz></select></label>
<button class=pri id=wsave style="width:100%">Save</button>
<div class=mut>Leave the name empty to turn the sync off. Wi-Fi and zone are used at the next boot.</div>
</div></details>

<details class=card open><summary>Firmware Update Centre</summary><div class=in>
<div class=row><div class=chip><b id=batPct>--</b><span>Battery</span></div><div class=chip><b id=batMv>--</b><span>Cell voltage</span></div></div>
<div class=row id=batWarn style="display:none;color:var(--bad)">Battery low. Charge the cell soon. Auto-off protects it at the critical level.</div>
<div class=row><div class=chip><b id=fwver>-</b><span>Firmware version</span></div><div class=chip><b id=fwfs>--</b><span>Custom frames</span></div></div>
<label class=f>Compiled firmware (.bin)<input type=file id=fwfile accept=".bin,application/octet-stream"></label>
<label class=f>OTA password<input type=password id=fwpass autocomplete=current-password placeholder="PICO access point password"></label>
<button class=pri id=fwUpload style="width:100%">Install firmware</button>
<div class=progress><s id=fwbar></s></div><div class=mut id=fwstatus>Choose a .bin file exported from Arduino IDE.</div>
<div class=mut>OTA uses HTTP Basic authentication (user: pico; password: your configured AP password). Keep PICO powered and close other dashboard activity during flashing. The device restarts after a successful update.</div>
<hr style="border:0;border-top:1px solid var(--line);margin:14px 0">
<div class=mut id=dev></div>
<div class=row><span class=mut id=sess></span><button class=s id=keep>Keep alive</button><button class="s bad" id=wifoff>Wi-Fi off</button></div>
<button class=bad id=rst style="width:100%">Factory reset</button>
</div></details>
<div id=toast></div>
<script>
const $=s=>document.querySelector(s);
const EMO=['Neutral','Happy','Curious','Sleepy','Annoyed','Mischief','Excited','Sad','Surprised','Love','Wink','Dizzy'];
const FACE=['o_o','^_^','o_O','-_-','>_<','>:)','*o*','T_T','O_O','<3 <3','^_~','@_@'];
const SCR=['Home','Menu','Reaction','RPS','Memory','Status','Clock','Stopwatch','Notes','Note view','Wi-Fi setup','Alert','Confirm reset','Snake','Pong','Emotion show','Pomodoro','Random','Countdown','Tic-tac-toe','Dodge','Custom animation','Digital dashboard','Calendar','System dashboard','Text board','Exam countdown','QR generator'];
const CATMOOD=['Happy','Sleepy','Curious','Grumpy','Playful','Lonely','Excited','Mischievous','Surprised','Shy','Confused','Hungry','Lazy','Jealous','Proud','Dreaming','Bored','Affectionate','Frightened','Hyperactive'];
const CATICON=['😸','😴','👀','😾','😹','🥺','🤩','😼','🙀','😽','😵‍💫','🍗','😪','😒','😺','💤','😐','😻','🙀','🤪'];
const MET=[['hap','Happy'],['ene','Energy'],['fri','Friend'],['cur','Curious'],['ann','Annoyed'],['msc','Mischief']];
let S={},chain=Promise.resolve(),first=true,tt,editingNote=-1;
let animFrames=[new Uint8Array(128)],animIndex=0;
function toast(m,bad){const t=$('#toast');t.textContent=m;t.className=bad?'show bad':'show';clearTimeout(tt);tt=setTimeout(()=>t.className='',2200)}
function call(p,d,m){const x=chain.then(()=>fetch(p,{method:'POST',body:new URLSearchParams(d||{})}).then(r=>{if(!r.ok)throw 0;return r.json()}));chain=x.catch(()=>{});x.then(()=>{if(m)toast(m)},()=>toast('No answer from PICO',1));return x}
function act(p,d,m,re){call(p,d,m).then(()=>{if(re)first=true;return load()}).catch(()=>{})}
function pad(n){return String(n).padStart(2,'0')}
function tzName(m){const a=Math.abs(m);return 'UTC'+(m<0?'-':'+')+pad(a/60|0)+':'+pad(a%60)}
function mk(tag,cls,txt){const e=document.createElement(tag);if(cls)e.className=cls;if(txt!=null)e.textContent=txt;return e}
function drawAnimGrid(){
 const g=$('#pxgrid');g.textContent='';
 for(let i=0;i<128;i++){const b=mk('button','px'+(animFrames[animIndex][i]?' on':''));b.type='button';b.setAttribute('aria-label','Pixel '+(i+1));b.onclick=()=>{animFrames[animIndex][i]^=1;b.classList.toggle('on',!!animFrames[animIndex][i])};g.append(b)}
 $('#afLabel').textContent='Frame '+(animIndex+1)+' / '+animFrames.length;
 $('#afDel').disabled=animFrames.length===1;
 $('#afAdd').disabled=animFrames.length>=4;
}
function animHex(){return animFrames.map(fr=>{let out='';for(let b=0;b<16;b++){let v=0;for(let k=0;k<8;k++)if(fr[b*8+k])v|=1<<k;out+=v.toString(16).padStart(2,'0')}return out}).join('')}
function fromHex(hex,n){animFrames=[];for(let f=0;f<n;f++){let a=new Uint8Array(128),chunk=hex.slice(f*32,f*32+32);for(let b=0;b<16;b++){let v=parseInt(chunk.slice(b*2,b*2+2),16)||0;for(let k=0;k<8;k++)a[b*8+k]=(v>>k)&1}animFrames.push(a)}animIndex=0;drawAnimGrid()}
function wireAnimation(){
 fetch('/anim',{cache:'no-store'}).then(r=>r.ok?r.json():null).then(o=>{if(o&&o.n>0&&o.data)fromHex(o.data,o.n)}).catch(()=>{});
 $('#afPrev').onclick=()=>{animIndex=(animIndex+animFrames.length-1)%animFrames.length;drawAnimGrid()};
 $('#afNext').onclick=()=>{animIndex=(animIndex+1)%animFrames.length;drawAnimGrid()};
 $('#afAdd').onclick=()=>{if(animFrames.length<4){animFrames.push(new Uint8Array(animFrames[animIndex]));animIndex=animFrames.length-1;drawAnimGrid()}};
 $('#afDup').onclick=()=>{if(animFrames.length<4){animFrames.splice(animIndex+1,0,new Uint8Array(animFrames[animIndex]));animIndex++;drawAnimGrid()}};
 $('#afDel').onclick=()=>{if(animFrames.length>1){animFrames.splice(animIndex,1);animIndex=Math.min(animIndex,animFrames.length-1);drawAnimGrid()}};
 $('#afClear').onclick=()=>{animFrames[animIndex].fill(0);drawAnimGrid()};
 $('#afSave').onclick=()=>{const data=animHex();call('/anim',{a:'save',n:animFrames.length,data},'Animation saved').then(()=>$('#afStatus').textContent='Saved '+animFrames.length+' frame(s) to PICO.').catch(()=>$('#afStatus').textContent='Save failed. Check connection and LittleFS space.')};
 $('#afPlay').onclick=()=>act('/anim',{a:'play',ms:$('#afSpeed').value},'Playing custom animation on OLED');
 drawAnimGrid();
}
async function drawQRPreview(){try{const r=await fetch('/qr',{cache:'no-store'});if(!r.ok)throw 0;const t=await r.text(),p=t.indexOf('\n'),size=+t.slice(0,p),bits=t.slice(p+1);if(!size||bits.length!==size*size)throw 0;const c=$('#qrPreview'),x=c.getContext('2d'),scale=4,q=4,total=(size+q*2)*scale,ox=(c.width-total)/2,oy=(c.height-total)/2;x.fillStyle='#fff';x.fillRect(0,0,c.width,c.height);x.fillStyle='#000';for(let y=0;y<size;y++)for(let xx=0;xx<size;xx++)if(bits[y*size+xx]==='1')x.fillRect(ox+(xx+q)*scale,oy+(y+q)*scale,scale,scale);c.style.display='block'}catch(e){toast('Could not load QR preview',1)}}
let calDate=new Date();
function drawCalendar(){const y=calDate.getFullYear(),m=calDate.getMonth(),first=new Date(y,m,1).getDay(),days=new Date(y,m+1,0).getDate();$('#calTitle').textContent=calDate.toLocaleString(undefined,{month:'long',year:'numeric'});const g=$('#calGrid');g.textContent='';['S','M','T','W','T','F','S'].forEach(x=>g.append(mk('b','mut',x)));for(let i=0;i<first;i++)g.append(mk('span'));for(let d=1;d<=days;d++){const e=mk('span',0,String(d));e.style.padding='7px 0';if(d===new Date().getDate()&&m===new Date().getMonth()&&y===new Date().getFullYear())e.style.background='var(--c2)',e.style.borderRadius='8px';g.append(e)}}
function build(){
  const f=$('#faces');EMO.forEach((n,i)=>{const b=mk('button','chip');b.dataset.i=i;b.append(mk('b',0,FACE[i]),mk('span',0,n));b.onclick=()=>act('/face',{emo:i,hold:1},n);f.append(b)});
  EMO.forEach((n,i)=>$('#semo').append(new Option(n,i)));
  CATMOOD.forEach((n,i)=>$('#catMoodPick').append(new Option(n,i)));
  [-720,-660,-600,-570,-540,-480,-420,-360,-300,-240,-210,-180,-120,-60,0,60,120,180,210,240,270,300,330,345,360,390,420,480,525,540,570,600,630,660,720,765,780,840].forEach(m=>$('#tz').append(new Option(tzName(m),m)));
  const mt=$('#meters');MET.forEach(([k,n])=>{mt.append(mk('span',0,n));const i=mk('i');i.append(mk('s'));i.id='m_'+k;mt.append(i)});
  document.querySelectorAll('input[type=range]').forEach(r=>{const o=$('#'+r.id+'V');r.u=()=>{if(o)o.textContent=r.value+(r.dataset.u||'')};r.oninput=r.u;r.u()});
}
function fill(){
  ['name','sar','mis','frq','ssid'].forEach(k=>$('#'+k).value=S[k]);
  $('#bri').value=S.bri;$('#dimEn').checked=!!S.dimEn;$('#dimFrom').value=S.dimFrom;$('#dimTo').value=S.dimTo;$('#dimLvl').value=S.dimLvl;
  $('#pass').value='';$('#pass').placeholder=S.hasPass?'(saved - leave blank to keep)':'password';$('#tz').value=S.tz;
  $('#cdn').value=S.cdn||'';$('#cdd').value=S.cdd||'';
  $('#boardText').value=S.boardText||'';$('#examName').value=S.examName||'Exam';$('#qrText').value=S.qrText||'';if(S.examDay)$('#examDate').value=new Date(S.examDay*86400000).toISOString().slice(0,10);$('#homeSecs').value=S.homeSecs||8;for(let i=0;i<4;i++)$('#hw'+i).checked=!!((S.homeMask==null?15:S.homeMask)&(1<<i));drawCalendar();
  $('#catOn').checked=!!S.catOn;$('#catSchedule').checked=!!S.sleepSchedule;$('#catBed').value=pad(S.bedtime/60|0)+':'+pad(S.bedtime%60);$('#catWake').value=pad(S.wakeTime/60|0)+':'+pad(S.wakeTime%60);$('#catMoodPick').value=S.catMood||0;
  document.querySelectorAll('input[type=range]').forEach(r=>r.u());
  const mn=$('#menu');if(!mn.children.length)S.menu.forEach((n,i)=>{const b=mk('button',0,n);b.onclick=()=>act('/menu',{i},n);mn.append(b)});
}
function batteryLive(){const p=$('#batPct');if(!p)return;p.textContent=S.batValid?S.batPct+'%':'--';$('#batMv').textContent=S.batValid?S.batMv+' mV':'--';$('#batWarn').style.display=S.batLow?'':'none';}
function live(){batteryLive();
  $('#nm').textContent=S.name;$('#fwver').textContent=S.version||'unknown';$('#catMoodNow').textContent=S.catMoodName||'Neutral';$('#chaosState').textContent=S.chaos?'CHAOS MODE':'Normal';$('#petbadge').textContent=CATICON[S.catMood||0]||'🐱';$('#fwfs').textContent=(S.animFrames||0)+' frames';if(document.activeElement!==$('#adaptOn'))$('#adaptOn').checked=!!S.adaptive;if(document.activeElement!==$('#adaptStrength'))$('#adaptStrength').value=S.adaptStrength||5;$('#adaptV').textContent=$('#adaptStrength').value;
  $('#clk').textContent=S.clk||'--:--';$('#dt').textContent=S.date?S.date+(S.clkOk?'':' (stale)'):'clock not set';
  $('#warn').style.display=S.clkOk?'none':'block';
  $('#scr').textContent=S.sleep?'Asleep':(SCR[S.scr]||'-');
  if(S.game){$('#gameInfo').textContent='Tic-tac-toe wins: '+S.game.tttWins+'  |  Dodge best: '+S.game.dodgeBest+'  |  Current Dodge score: '+S.game.dodgeScore+(S.game.dodgeOver?' (crashed)':'');}
  document.querySelectorAll('#faces button').forEach(b=>b.classList.toggle('on',!!S.hold&&+b.dataset.i===S.hemo));
  $('#holdTxt').textContent=S.hold?'Holding: '+EMO[S.hemo]:'Tap a face to set it. It stays until released.';
  $('#release').disabled=!S.hold;
  $('#shGo').textContent=S.shOn?'Stop':'Start';$('#shRand').classList.toggle('on',!!S.shRand);$('#shPause').classList.toggle('on',!!S.shPause);
  $('#shTxt').textContent=S.shOn?'Showing: '+EMO[S.shIdx]:'Runs on PICO until you stop it.';
  $('#cdl').textContent=S.cdd?(S.cdl==null?'Set the clock first':S.cdl>0?S.cdl+' days':S.cdl==0?'Today!':'Done'):'No date set';
  const nl=$('#notes');nl.textContent='';
  if(!S.notes.length)nl.append(mk('div','mut','No messages yet.'));
  S.notes.forEach(n=>{const r=mk('div','note');const meta=(n.pri===2?'URGENT':n.pri===1?'IMPORTANT':'NORMAL')+' · '+(n.daily?'daily':'one-time')+' · repeat '+n.rep+'m';const box=mk('div');box.append(mk('b',0,n.t+'  '+n.m),mk('div','mut',meta));r.append(box);
    const show=mk('button','pri','Show');show.onclick=()=>act('/note',{a:'show',i:n.i},'Showing on PICO');
    const edit=mk('button',0,'Edit');edit.onclick=()=>{editingNote=n.i;$('#ntx').value=n.m;$('#ntm').value=n.t;$('#npri').value=n.pri||0;$('#nrep').value=n.rep||5;$('#ndaily').checked=!!n.daily;$('#nauto').checked=!!n.en;$('#nadd').textContent='Update note';$('#ntx').focus()};
    const e=mk('button',0,n.en?'On':'Off');e.onclick=()=>act('/tog',{i:n.i});
    const done=mk('button',0,'Done');done.onclick=()=>act('/note',{a:'done',i:n.i},'Reminder acknowledged');
    const d=mk('button','bad','Delete');d.onclick=()=>act('/del',{i:n.i});r.append(show,edit,done,e,d);nl.append(r)});
  MET.forEach(([k])=>$('#m_'+k).firstChild.style.width=S[k]+'%');
  cfgShow();tick();
  const u=S.up,h=u/3600|0;
  if(S.examDay){const now=Math.floor((Date.now()-new Date().getTimezoneOffset()*60000)/86400000);const left=S.examDay-now;$('#examLeft').textContent=left>0?left+' days remaining':left===0?'Exam day!':Math.abs(left)+' days ago';}else $('#examLeft').textContent='No exam set';
  $('#dev').textContent='Uptime '+h+'h '+pad(u/60%60|0)+'m  |  Free memory '+(S.heap/1024|0)+' KB  |  Games '+S.gp+'  |  Pokes '+S.pk;
}
async function load(){
  try{const r=await fetch('/api/s',{cache:'no-store'});if(!r.ok)throw 0;S=await r.json();S.at=Date.now();
    if(first){fill();first=false}live();$('#pill').className='pill on';$('#pill').textContent='online'}
  catch(e){$('#pill').className='pill';$('#pill').textContent='offline'}
}
function deb(f,ms){let t;return(...a)=>{clearTimeout(t);t=setTimeout(()=>f(...a),ms)}}
function wire(){
  $('#boardSend').onclick=()=>{const txt=$('#boardText').value.trim();if(txt)act('/utility',{a:'text',txt},'Text sent to OLED')};
  $('#examSave').onclick=()=>{if(!$('#examDate').value)return toast('Choose an exam date',1);act('/utility',{a:'exam',name:$('#examName').value,date:$('#examDate').value},'Exam countdown saved')};
  $('#qrShow').onclick=()=>{const txt=$('#qrText').value.trim();if(!txt)return toast('Enter text or a URL',1);call('/utility',{a:'qr',txt},'QR generated on dashboard and OLED').then(()=>drawQRPreview()).catch(()=>{})};
  $('#homeSave').onclick=()=>{let mask=0;for(let i=0;i<4;i++)if($('#hw'+i).checked)mask|=1<<i;if(!mask)return toast('Select at least one widget',1);act('/utility',{a:'home',mask,secs:$('#homeSecs').value},'Home rotation saved')};
  $('#calPrev').onclick=()=>{calDate.setMonth(calDate.getMonth()-1);drawCalendar()};$('#calNext').onclick=()=>{calDate.setMonth(calDate.getMonth()+1);drawCalendar()};
  $('#release').onclick=()=>act('/face',{hold:0},'Released');
  $('#tttStart').onclick=()=>act('/game',{g:'ttt',a:'start'},'Tic-tac-toe started');
  $('#dodgeStart').onclick=()=>act('/game',{g:'dodge',a:'start'},'Dodge started');
  document.querySelectorAll('[data-g]').forEach(b=>b.onclick=()=>act('/game',{g:b.dataset.g,a:b.dataset.a}));
  $('#send').onclick=()=>{const t=$('#txt').value.trim();act('/say',{txt:t,emo:$('#semo').value,ms:$('#sms').value},t?'Sent':'Face set');$('#txt').value=''};
  const bp=deb(v=>call('/bright',{v}),120);
  $('#bri').oninput=e=>bp(e.target.value);
  $('#bri').onchange=e=>act('/bright',{v:e.target.value,save:1},'Brightness saved');
  const dp=deb(v=>call('/dim',{lvl:v,p:1}),120);
  $('#dimLvl').oninput=e=>dp(e.target.value);
  $('#dimSave').onclick=()=>act('/dim',{en:$('#dimEn').checked?1:0,from:$('#dimFrom').value,to:$('#dimTo').value,lvl:$('#dimLvl').value},'Schedule saved');
  $('#shGo').onclick=()=>act('/show',{a:S.shOn?'stop':'start'});
  $('#shNext').onclick=()=>act('/show',{a:'next'});
  $('#shRand').onclick=()=>act('/show',{a:'rand',v:S.shRand?0:1});
  $('#shPause').onclick=()=>act('/show',{a:'pause',v:S.shPause?0:1});
  const roll=s=>{s=Math.max(2,Math.min(100,s|0));call('/roll',{s}).then(r=>{$('#rres').textContent=s==2?(r.v?'TAILS':'HEADS'):r.v+'  (d'+s+')'}).catch(()=>{})};
  document.querySelectorAll('[data-s]').forEach(b=>b.onclick=()=>roll(+b.dataset.s));
  $('#rgo').onclick=()=>roll($('#rn').value);
  $('#cdSave').onclick=()=>{if(!$('#cdd').value)return toast('Pick a date',1);act('/cd',{cdn:$('#cdn').value,cdd:$('#cdd').value},'Countdown saved')};
  $('#cdClr').onclick=()=>act('/cd',{cdd:''},'Cleared',1);
  document.querySelectorAll('[data-k]').forEach(b=>b.onclick=()=>act('/key',{i:b.dataset.k,l:0}));
  $('#home').onclick=()=>act('/key',{i:3,l:1});
  $('#nadd').onclick=()=>{const t=$('#ntx').value.trim();if(!t)return toast('Type a message',1);const data={txt:t,tm:$('#ntm').value,pri:$('#npri').value,rep:$('#nrep').value,daily:$('#ndaily').checked?1:0,auto:$('#nauto').checked?1:0};if(editingNote>=0){data.i=editingNote;act('/edit',data,'Note updated');editingNote=-1;$('#nadd').textContent='Save note / reminder'}else act('/add',data,'Reminder saved');$('#ntx').value=''};
  $('#catSave').onclick=()=>{const hm=s=>{const a=s.split(':').map(Number);return a[0]*60+a[1]};act('/cat',{on:$('#catOn').checked?1:0,schedule:$('#catSchedule').checked?1:0,bed:hm($('#catBed').value),wake:hm($('#catWake').value),mood:$('#catMoodPick').value},'Cat settings saved')};
  $('#psave').onclick=()=>act('/save',{name:$('#name').value,sar:$('#sar').value,mis:$('#mis').value,frq:$('#frq').value},'Saved');
  $('#tset').onclick=()=>act('/time',{t:Math.floor(Date.now()/1000-new Date().getTimezoneOffset()*60)},'Time set');
  $('#wsave').onclick=()=>act('/wifi',{ssid:$('#ssid').value,pass:$('#pass').value,tz:$('#tz').value},'Saved',1);
  $('#fwUpload').onclick=uploadFirmware;
  $('#adaptStrength').oninput=e=>$('#adaptV').textContent=e.target.value;
  $('#adaptSave').onclick=()=>act('/adapt',{on:$('#adaptOn').checked?1:0,strength:$('#adaptStrength').value},'Adaptive personality saved');
  $('#rst').onclick=()=>{if(confirm('Erase everything on PICO?'))call('/reset').catch(()=>{})};
}
function uploadFirmware(){
 const file=$('#fwfile').files[0],pass=$('#fwpass').value;
 if(!file)return toast('Choose a firmware .bin file first',1);
 if(!file.name.toLowerCase().endsWith('.bin'))return toast('Select a .bin firmware file',1);
 if(!pass)return toast('Enter the PICO access point password',1);
 if(!confirm('Flash '+file.name+' ('+Math.ceil(file.size/1024)+' KB)? Keep PICO powered.'))return;
 $('#fwUpload').disabled=true;$('#fwbar').style.width='0%';$('#fwstatus').textContent='Connecting to PICO…';
 const x=new XMLHttpRequest();x.open('POST','/update');x.setRequestHeader('Authorization','Basic '+btoa('pico:'+pass));
 x.upload.onprogress=e=>{if(e.lengthComputable){let pc=Math.round(e.loaded/e.total*100);$('#fwbar').style.width=pc+'%';$('#fwstatus').textContent='Uploading firmware: '+pc+'%'}};
 x.onload=()=>{let msg='',result=null;try{result=JSON.parse(x.responseText);msg=result.message||''}catch(e){}
   if(x.status>=200&&x.status<300&&result&&result.ok===1){$('#fwbar').style.width='100%';$('#fwstatus').textContent=msg||'Upload accepted. Waiting for PICO to restart…';setTimeout(()=>{let n=0,probe=setInterval(()=>{fetch('/api/s',{cache:'no-store'}).then(r=>{if(r.ok){clearInterval(probe);$('#fwstatus').textContent='PICO is back online. Reloading dashboard…';setTimeout(()=>location.reload(),900)}}).catch(()=>{});if(++n>30){clearInterval(probe);$('#fwstatus').textContent='PICO has restarted or is unavailable. Reconnect to its access point and reopen the dashboard.'}},1500)},4500)}
   else $('#fwstatus').textContent='Update failed (HTTP '+x.status+'). '+(msg||'Check the OTA password, .bin file, flash space and firmware compatibility.');
   $('#fwUpload').disabled=false;
 };
 x.onerror=()=>{$('#fwstatus').textContent='Connection lost during update. Do not power-cycle immediately; wait and reconnect.';$('#fwUpload').disabled=false};
 const fd=new FormData();fd.append('firmware',file,file.name);x.send(fd);
}
function fmtSw(ms){const c=ms/10|0;return pad(c/6000|0)+':'+pad(c/100%60|0)+'.'+pad(c%100)}
function tick(){
  if(!S.po)return;
  const dt=Date.now()-(S.at||Date.now());
  const l=S.po.r?Math.max(0,S.po.l-dt):S.po.l,s=Math.round(l/1000);
  $('#poT').textContent=pad(s/60|0)+':'+pad(s%60);
  $('#poM').textContent=S.po.b?'Break':'Work';$('#poGo').textContent=S.po.r?'Pause':'Start';
  $('#swT').textContent=fmtSw(S.sw.r?S.sw.ms+dt:S.sw.ms);$('#swL').textContent=S.sw.lap?'Lap '+fmtSw(S.sw.lap):'';
  $('#swGo').textContent=S.sw.r?'Stop':'Start';
  const p=Math.max(0,Math.round(S.pl-dt/1000));$('#sess').textContent='Wi-Fi session ends in '+(p/60|0)+':'+pad(p%60);
}
function cfgShow(){
  document.querySelectorAll('[data-c]').forEach(el=>{
    const k=el.dataset.c;
    if(el.tagName==='BUTTON'){el.classList.toggle('on',+S[k]===+el.dataset.v);return}
    if(el===document.activeElement||Date.now()-(el._t||0)<1500)return;
    if(el.type==='checkbox')el.checked=!!+S[k];else el.value=S[k];
    cfgLab(el);
  });
}
function cfgLab(el){
  const l=el.closest('label'),o=l&&l.querySelector('.val');if(!o)return;
  o.textContent=(el.dataset.c==='dpm'&&+el.value===0)?'never':el.value+(el.dataset.u||'');
}
function wireExtra(){
  document.querySelectorAll('[data-c]').forEach(el=>{
    const k=el.dataset.c;
    if(el.tagName==='BUTTON'){el.onclick=()=>{S[k]=+el.dataset.v;cfgShow();call('/cfg',{[k]:el.dataset.v},'Saved').catch(()=>{})};return}
    el.addEventListener('input',()=>{el._t=Date.now();cfgLab(el)});
    el.addEventListener('change',()=>{el._t=Date.now();const v=el.type==='checkbox'?(el.checked?1:0):el.value;S[k]=+v;call('/cfg',{[k]:v},'Saved').catch(()=>{})});
  });
  $('#poGo').onclick=()=>act('/pomo',{a:'toggle'});
  $('#poRst').onclick=()=>act('/pomo',{a:'reset'});
  $('#poMode').onclick=()=>act('/pomo',{a:'mode'});
  $('#poOpen').onclick=()=>act('/menu',{i:10},'Opened');
  $('#swGo').onclick=()=>act('/sw',{a:'toggle'});
  $('#swLap').onclick=()=>act('/sw',{a:'lap'});
  $('#swOpen').onclick=()=>act('/menu',{i:15},'Opened');
  $('#pSleep').onclick=()=>act('/act',{a:'sleep'},'Going to sleep');
  $('#pWake').onclick=()=>act('/act',{a:'wake'},'Awake');
  $('#pLed').onclick=()=>act('/act',{a:'led',v:2},'Blinking');
  $('#keep').onclick=()=>act('/act',{a:'keep'},'Session extended');
  $('#wifoff').onclick=()=>{if(confirm('Turn PICO Wi-Fi off? Reopen it from Menu > Wi-Fi setup.'))call('/act',{a:'stopwifi'},'Wi-Fi turning off').catch(()=>{})};
}
let mb=false;
function draw(h){
  const x=$('#cv').getContext('2d'),im=x.createImageData(128,64),d=im.data,inv=+S.inv;
  for(let i=0;i<1024;i++){const b=parseInt(h.substr(i*2,2),16),px=i%128,pg=i>>7;
    for(let k=0;k<8;k++){let on=(b>>k)&1;if(inv)on^=1;const o=((pg*8+k)*128+px)*4;d[o]=on?196:7;d[o+1]=on?232:12;d[o+2]=on?255:18;d[o+3]=255}}
  x.putImageData(im,0,0);
}
async function mirror(){
  if(mb||document.hidden||!$('#mir').open)return;
  mb=true;
  try{const r=await fetch('/api/screen',{cache:'no-store'});if(r.ok)draw(await r.text())}catch(e){}
  mb=false;
}
build();wire();wireExtra();wireAnimation();load();
setInterval(()=>{if(!document.hidden)load()},3000);
setInterval(mirror,700);
setInterval(tick,500);
</script></body></html>)rawliteral";
