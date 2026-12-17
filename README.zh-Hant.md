# 本地音樂播放器

[English](README.md) | [廣東話版](#本地音樂播放器)

一個輕量、注重私隱嘅音樂播放器，完全喺瀏覽器入面運行。喺你部裝置揀音樂檔，即刻播得，唔會上傳任何檔案，歌單亦唔會儲存。

**網站：** https://henry-muse.github.io/

介面有英文同廣東話（繁體中文）兩個版本。預設係英文，會自動跟返你瀏覽器嘅語言，隨時可以用 EN / 廣東話 按鈕切換。

## 功能

- **本地播放** — 支援 FLAC、MP3、APE、M4A 同 WAV。你嘅檔案唔會離開你部裝置。
- **可拖動歌單** — 拖動就可以改次序，撳歌名即刻播放。歌單只限今次使用，唔會儲存。
- **播放控制** — 播放／暫停、上一首／下一首、進度條、音量／靜音、隨機、循環，仲有歌名同時間顯示。
- **Sound Enhancer** — 類似 iTunes 嘅音效增強器，有開關掣同分段 slider（0／25／50／75／100）。
- **Brick-wall 濾波器** — 高通濾波器（10–200 Hz）同低通濾波器（7,000–20,000 Hz），各自有開關掣同 slider，用多級串聯濾波做到陡峭斜率。
- **Visualizer** — Windows Media Player 風格嘅視覺效果，預設關閉，有全螢幕按鈕同自動隱藏嘅螢幕控制。款式包括 Spectrum Bars、Bars + Wave、Alchemy Plasma、Oscilloscope、OIIA 旋轉貓同 3D 旋轉 disco 波。
- **Rainbow Disco 效果** — 一個開關掣，可以喺任何 visualizer 款式加彩虹光束、閃爍同 RGB 循環變色，disco  feel 十足。
- **DSF 播放** — DSF（同 DFF）檔案會喺瀏覽器用自 host 嘅解碼器解做 PCM 再播，唔使上傳，唔使靠 CDN。因為瀏覽器只出 PCM，DSD 會轉做 PCM（例如 DSD64 轉做 88.2 kHz），唔係原生 DSD 直出。
- **Mega Bass / Groove** — Sony 卡式帶年代嘅效果，放喺 LPF 控制隔籬：開關掣、揀 Mega Bass 定 Groove 嘅 mode toggle，同四級 slider（0／25／50／75／100）。
- **頭像 DJ 捽碟 visualizer** — 頭像化身 DJ 捽碟，跟住音樂郁，係其中一個 visualizer 款式。
- **彩虹邊框** — 一條彩虹邊框沿住 visualizer 四條邊走，有獨立開關掣（全螢幕 OSD 都有）。切到 New Rally-X 同 Pac-Man 款式嗰陣會自動著埋。
- **New Rally-X visualizer** — 原版俯視樣：橙色路網、綠色草地磚、藍色玩家車，後面三架紅車追住。路線隨機生成，藍車喺路口隨機揀路跑，煙量跟住低音，燻到敵車會減速。會顯示分數同 stage，冇 smoke meter，冇雷達小地圖。角色同旗仔跟返原版 CAST 圖：藍色 MY CAR、紅色 RED CAR、黃旗 checkpoint、紅字 S special 同 L lucky 旗、石頭（危險）、黃色煙霧。淨係敵車靠近先放煙，唔係長期噴。
- **全螢幕 visualizer overlay** — 全螢幕嗰陣下面有條好似睇片咁嘅 overlay：歌名、進度條加現時／總時間、上一首／播放暫停／下一首掣、音量，仲有 Rainbow Disco、Rainbow Border 同換款式。郁滑鼠或者㩒下螢幕就出嚟，播緊歌唔郁 4 秒自動收埋。
- **Pac-Man visualizer** — Pac-Man 喺霓虹迷宮食豆、食鬼，食到大力丸啲鬼會變藍驚青。迷宮每次隨機生成，同放屁車一樣玩法，唔再係固定迷宮喺度轉圈。
- **FLAC 轉換器** — 獨立網頁 https://henry-muse.github.io/converter/，用同一堆 DSP 效果（Sound Enhancer、brick-wall 濾波器、Mega Bass／Groove）處理音樂檔再出返 FLAC，有實時 preview，仲會抄返原本檔案嘅文字 tag。
- **Autotune** — 獨立網頁 https://henry-muse.github.io/autotune/，卡拉 OK 式 autotune：上傳一首歌，用相位相減抽走中間人聲（剩返啲當和音），播伴奏跟住唱錄音，修音之後再 P 返落首歌。可以出 WAV 或者 FLAC。實時模式用耳機即唱即修音。Key 可以自動偵測或者自己揀。
- **放屁車** — Android 遊戲，介紹頁喺 https://henry-muse.github.io/fart-car/。Touch screen 俯視 New Rally-X 玩法：每關隨機迷宮，藍車食 6 支黃旗，後面三架紅車追，虛擬方向掣轉向，仲有粒「放屁」掣放煙燻暈敵車。設定有彩虹邊框同 8-bit 音樂開關。喺介紹頁下載 APK（約 713KB，唔使任何權限）。
- **gdconv** — 獨立網頁 https://henry-muse.github.io/gdconv/，一個研究工具，用公式將 .nes 檔案轉做舊式磁碟格式（唔跟固定 template），包括幾個有 protect 嘅 mapper（1、4、16、23、25、87）嘅自動 patch／trainer 轉換，證明唔到安全嘅遊戲會拒絕，唔亂估。入面有格式說明，仲有試機回報功能，記低邊啲轉換喺真機玩到；自訂註解會寫入 CSV 記錄。全部喺瀏覽器本地運行，檔案由你自己提供，唔會上傳或者儲存。
- **DCS420 TIFF 轉 DNG** — 獨立網頁 https://henry-muse.github.io/dcs420/，將 Kodak DCS420 相機直出 TIFF 轉做 CFA DNG（GRBG Bayer 馬賽克原封不動保留，相機線性化曲線、EXIF 同縮圖跟埋）。揀一張下載一張 DNG，揀多張自動 zip 埋一份下載。冇任何設定，全部喺瀏覽器本地運行，檔案唔會上傳。由 VintageGadgetHK 呈獻。
- **sfconv** — 獨立網頁 https://henry-muse.github.io/sfconv/，一個研究工具，將你提供嘅 16-bit 主機遊戲檔案轉做舊式磁碟裝置格式，斬件之餘仲可以打包成 1.44MB floppy IMG。自動偵測記憶體佈局同 copier header，可選 copy protection、region、SlowROM 同 checksum 修復。全部喺瀏覽器本地運行；只可用你合法擁有或者自己 dump 嘅檔案，本站唔提供、唔上傳、唔儲存任何檔案。由 VintageGadgetHK 呈獻。
- **emu** — 獨立簡陋模擬器網頁 https://henry-muse.github.io/emu/（v1.0）。可以跑你自己提供嘅 .nes（大部分 mapper，唔再限制）、博士磁碟面同 FDS 磁碟，手動入碟／蚊碟／換碟，有備註欄（打 TEST_MODE_1 即刻用 BIOS 開機）同 RAM dump 下載。BIOS 唔包、唔上傳：將你自己嘅 8KB BIOS 檔（例如 VTGD6.BIN）放喺網頁旁邊會靜靜雞自動讀入，或者手動揀，檔案啱先會出現 BIOS 開機掣。預設有聲。由 VintageGadgetHK 呈獻。
- **D100mod（D100 Curve）** — 獨立網頁 https://henry-muse.github.io/D100mod/，用嚟 tune 你自己提供嘅 Nikon D100 firmware 檔（R100200C.BIN）入面嘅 tone curve，再打包修改版 firmware 下載。有原廠／Log v2／Log v3 預設、可拖圓點嘅自訂 curve、相片預覽，同可選嘅 VGHK EXIF 型號、Display P3 ICC 標籤同 VGH 檔名／folder 改名。全部喺瀏覽器本地運行，本站唔提供、唔上傳、唔儲存任何 firmware。刷修改版 firmware 有變磚風險，只可用喺可犧牲嘅機身，並保留原廠 firmware。由 VintageGadgetHK 呈獻。

## 授權

- **呢個播放器（`index.html`）** — 由 Muse 製作，暫時未揀授權條款。
- **DSD 解碼器（`vendor/decode-dsd.js`）** — 嚟自 audiojs 嘅 `@audio/decode-dsd` v1.0.0，MIT 授權，版權所有 (c) 2025 audiojs。完整授權條文喺 `vendor/LICENSE`。解碼器係由原本嘅 source bundle 出嚟，除咗將佢變成瀏覽器 global（`window.DecodeDSD`）之外冇改過。
- **FLAC 編碼器（`converter/worker/`）** — 嚟自 [Rillke/flac.js](https://github.com/Rillke/flac.js)（FLAC 1.5.0 嘅 Emscripten 版本），FLAC 轉換器用佢嚟編碼。嗰個 project 入面最嚴格嘅授權係 GNU General Public License 第 3 版，完整授權條文喺 `converter/LICENSE-flac.js.md`，source 喺 https://github.com/Rillke/flac.js。`FlacEncoder.js` 只係改咗指向 encoder-only 版本（`wasm/flac.encoder.js`／`wasm/flac.encoder.wasm.png`）。WASM 檔案係用 base64 擺喺 `wasm/flac.encoder.wasm.png` 入面，因為上傳工具只處理到 UTF-8 文字，`FlacEncoder.js` 喺 runtime 會解返做 bytes。
- **gdconv（`gdconv/index.html`）** — © 2026 VintageGadgetHK。gdconv 原創轉換程式、圖示、音樂及文字版權所有，保留一切權利；未經事先書面許可，不得作商業用途、轉售或以銷售為目的再分發。以下測試核心不在此聲明範圍內，繼續以 GPL v2 授權，源碼見 `gdconv/tester-source/`。
- **gdconv 測試核心（`gdconv/tester-core.js`）** — 改編自 NintendulatorNRS 模擬器（Quietust 原作、NewRisingSun 維護，GPL v2 授權），只保留博士磁碟裝置部分，另加直接磁碟檔案載入器（唔需要 BIOS 檔案）。對應源碼、build script 同 GPL v2 授權全文喺 `gdconv/tester-source/`（見 `gdconv/tester-source/README.md` 同 `gdconv/tester-source/COPYING`）。檔案入面嘅 Emscripten runtime glue 係 Emscripten 授權（MIT 類）。
- **emu core（`emu/emu-core.js`）** — 改編自 NintendulatorNRS 模擬器（Quietust 原作、NewRisingSun 維護，GPL v2），博士磁碟裝置加 FDS drive register，用嚟行用戶自己提供嘅 BIOS。修改版源碼喺 `emu/source/gd_emu.cpp`，其餘喺 `gdconv/tester-source/`；授權見 `emu/source/COPYING`。唔包 BIOS。
- **jsnes（`emu/jsnes.min.js`）** — Ben Firshman 等人嘅 JavaScript NES 模擬器，Apache License 2.0（見 `emu/LICENSE-jsnes`），emu 用嚟跑 .nes，另外喺 `emu/extra-mappers.js` 補返其他 mapper。
- **D100mod（`D100mod/index.html`）** — © 2026 VintageGadgetHK。D100 Curve 網頁原創程式及文字版權所有，保留一切權利；未經事先書面許可，不得作商業用途、轉售或以銷售為目的再分發。本頁不包含或分發任何 Nikon firmware，firmware 檔由你自己提供。由 VintageGadgetHK 呈獻。
- **sfconv（`sfconv/index.html`）** — 轉換邏輯改編自 uCON64（GPL v2 或更新版本），本頁同樣以 GPL v2 或更新版本授權，源碼即係網頁本身。由 VintageGadgetHK 呈獻。
- **iPad Pro Speaker DSP** — 獨立開關掣（預設關閉，訊號鏈最尾，喺濾波器同 Sound Enhancer 之後），用軟件模擬 iPad Pro 喇叭 DSP：方向感應分頻（直向 320 Hz／橫向 240 Hz）、虛擬低音同響度等化、低頻壓縮加振膜保護、串音消除拉闊音場。仲有自己嘅全螢幕按鈕，轉機身嗰陣唔會覺得古怪。注意：瀏覽器只出立體聲，所以呢個係軟件模擬，唔係四隻硬件喇叭。

## 點樣用

1. 打開 https://henry-muse.github.io/
2. 喺你部裝置揀音樂檔（或者直接拖入去）。
3. 撳一首歌即刻播放，用開關掣同 slider 調校音色。

## 技術

- 單一獨立 HTML 檔案 — 唔需要 build、唔需要伺服器、唔需要額外依賴。
- 用 Web Audio API 做播放、濾波、音效增強同視覺效果。
- 任何現代瀏覽器都用到。APE 解碼要睇瀏覽器支唔支援，播唔到嗰陣播放器會提示你。

## 鳴謝

由 **VintageGadgetHK** 呈獻。

- **NintendulatorNRS 模擬器（Quietust 原作、NewRisingSun 維護）** — 多謝你哋嘅開源模擬核心，gdconv 嘅測試器就係改編自佢，我哋亦用咗入面嘅裝置 logic 去分析遊戲點行；亦多謝你哋一直保存住呢段歷史。
- **Benny 師兄** — 多謝你一路以嚟幫手試機、協助同指點。
- **Muse** — 多謝你一齊研究、製作同記錄低呢一切。

## 製作

由 **Muse**（Meta 嘅個人 AI 助手）製作。
