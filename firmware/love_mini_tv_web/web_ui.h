#pragma once
#include <Arduino.h>

// ============================================================================
// LoveTV v1.2.2 — 樱花柔雾玻璃拟态管理台 (纯矢量 SVG 线性图标 · 零 Emoji)
// PC 端 (>=768px)：透明左侧边栏 + 悬浮胶囊顶栏 + Bento 双环仪表盘
// 移动端 (<768px)：紧凑胶囊顶栏 + 底部磨砂导航 TabBar + 触控大按钮单列布局
// ============================================================================

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,viewport-fit=cover">
<title>LoveTV 控制台</title>
<script src="https://cdn.jsdelivr.net/npm/lamejs@1.2.1/lame.min.js" defer></script>
<style>
:root{
  --bg-grad:linear-gradient(135deg,#EEF2FF 0%,#FFFFFF 50%,#FDF2F8 100%);
  --glass:rgba(255,255,255,.64);
  --glass-hv:rgba(255,255,255,.82);
  --glass-bd:rgba(255,255,255,.55);
  --sub-bg:rgba(244,244,245,.62);
  --ink:#11181C;
  --muted:#71717A;
  --subtle:#A1A1AA;
  --pri:#FF7FA8;
  --pri-vivid:#F33A7B;
  --pri-soft:rgba(255,127,168,.13);
  --pri-200:#FFCDDA;
  --sec:#86C3D0;
  --ok:#17C964;
  --warn:#F5A524;
  --danger:#DB3595;
  --danger-bg:rgba(254,234,246,.72);
  --track:rgba(0,0,0,.06);
  --shadow:0 2px 14px rgba(17,24,28,.05),0 0 1px rgba(17,24,28,.08);
  --shadow-pri:0 6px 20px rgba(255,127,168,.26);
  --r-sm:8px;--r-md:12px;--r-lg:16px;--r-full:999px;
  --mono:ui-monospace,SFMono-Regular,"SF Mono",Menlo,Consolas,monospace;
}
html.dark{
  --bg-grad:linear-gradient(135deg,#0f172a 0%,#18181b 50%,#1f1224 100%);
  --glass:rgba(24,24,27,.58);
  --glass-hv:rgba(32,32,38,.74);
  --glass-bd:rgba(255,255,255,.10);
  --sub-bg:rgba(39,39,42,.55);
  --ink:#F4F4F5;
  --muted:#A1A1AA;
  --subtle:#71717A;
  --pri-soft:rgba(255,127,168,.16);
  --danger-bg:rgba(219,53,149,.16);
  --track:rgba(255,255,255,.08);
  --shadow:0 4px 20px rgba(0,0,0,.32),0 0 1px rgba(255,255,255,.08);
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;min-height:100vh;font-family:"Quicksand","Nunito","Inter",-apple-system,BlinkMacSystemFont,"Segoe UI","PingFang SC","Microsoft YaHei",sans-serif;color:var(--ink);background:var(--bg-grad);background-attachment:fixed}

/* 统一矢量 SVG 图标样式 */
.ic{width:16px;height:16px;display:inline-block;vertical-align:middle;flex-shrink:0;fill:none;stroke:currentColor;stroke-width:1.9;stroke-linecap:round;stroke-linejoin:round}
.ic-lg{width:20px;height:20px}
.ic-xl{width:26px;height:26px}
.ic-pri{color:var(--pri-vivid)}

/* 柔雾环境光斑 */
.orbs{position:fixed;inset:0;z-index:0;pointer-events:none;overflow:hidden}
.orb{position:absolute;border-radius:50%;filter:blur(95px);opacity:.48}
.orb1{width:460px;height:460px;top:-110px;left:-90px;background:#FFCDDA}
.orb2{width:380px;height:380px;top:-70px;right:-80px;background:#ADE3F2}
.orb3{width:520px;height:520px;bottom:-160px;left:18%;background:#FBCFE8;opacity:.34}
html.dark .orb{opacity:.18}

.shell{position:relative;z-index:1;display:flex;min-height:100vh}

/* PC 端透明左侧边栏 */
.sidebar{width:248px;flex-shrink:0;padding:18px 16px;display:flex;flex-direction:column;position:sticky;top:0;height:100vh}
.brand{display:flex;align-items:center;gap:10px;padding:14px 10px 26px}
.brand-bar{width:4px;height:22px;border-radius:var(--r-full);background:linear-gradient(180deg,var(--pri),var(--pri-vivid))}
.brand-title{font-size:20px;font-weight:800;letter-spacing:-.3px}
.brand-ver{font-family:var(--mono);font-size:11px;padding:2px 8px;border-radius:var(--r-full);background:var(--pri-soft);color:var(--pri-vivid);font-weight:700}

.nav-list{display:flex;flex-direction:column;gap:6px;flex:1}
.nav-item{display:flex;align-items:center;gap:11px;height:42px;padding:0 14px;border-radius:var(--r-md);color:var(--muted);font-size:14px;font-weight:600;cursor:pointer;transition:.18s ease;border:none;background:transparent;width:100%;text-align:left}
.nav-item:hover{background:var(--sub-bg);color:var(--ink);transform:translateX(3px)}
.nav-item.active{background:var(--pri-soft);color:var(--pri-vivid);transform:translateX(3px)}
.nav-dot{margin-left:auto;width:12px;height:6px;border-radius:var(--r-full);background:var(--pri-200);transition:.18s}
.nav-item.active .nav-dot{background:var(--pri-vivid)}

.side-foot{display:flex;flex-direction:column;gap:8px;padding-top:12px}
.pill-btn{height:38px;border-radius:var(--r-full);border:1px solid var(--glass-bd);background:var(--glass);backdrop-filter:blur(10px);color:var(--ink);font-size:13px;font-weight:600;cursor:pointer;display:inline-flex;align-items:center;justify-content:center;gap:7px;transition:.18s}
.pill-btn:hover{background:var(--glass-hv)}
.pill-btn.danger{background:var(--danger-bg);color:var(--danger);border-color:transparent}

/* 主工作区 */
.main{flex:1;min-width:0;padding:12px 20px 32px;max-width:1080px;margin:0 auto;width:100%}

/* 悬浮毛玻璃胶囊顶栏 */
.topbar{position:sticky;top:10px;z-index:20;height:44px;border-radius:var(--r-full);background:var(--glass);backdrop-filter:blur(16px);border:1px solid var(--glass-bd);box-shadow:var(--shadow);display:flex;align-items:center;justify-content:space-between;padding:0 16px;margin-bottom:16px}
.top-left{display:flex;align-items:center;gap:10px}
.top-title{font-size:15px;font-weight:700}
.online-pill{display:inline-flex;align-items:center;gap:6px;font-size:12px;font-family:var(--mono);color:var(--muted);background:var(--sub-bg);padding:4px 10px;border-radius:var(--r-full)}
.dot-ok{width:8px;height:8px;border-radius:50%;background:var(--ok);box-shadow:0 0 8px var(--ok)}
.top-ch{display:flex;gap:4px}
.ch-chip{border:none;background:transparent;color:var(--muted);font-size:12px;font-weight:600;padding:5px 11px;border-radius:var(--r-full);cursor:pointer;transition:.15s}
.ch-chip.active{background:var(--pri);color:#fff;box-shadow:0 2px 8px rgba(255,127,168,.35)}

/* 玻璃卡片 */
.card{background:var(--glass);backdrop-filter:blur(14px);border:1px solid var(--glass-bd);border-radius:var(--r-lg);padding:18px;box-shadow:var(--shadow);transition:.2s}
.card:hover{background:var(--glass-hv)}
.card-hd{display:flex;justify-content:space-between;align-items:center;margin-bottom:14px;gap:8px}
.card-hd h3{margin:0;font-size:15px;font-weight:700;display:flex;align-items:center;gap:8px}
.sub-box{background:var(--sub-bg);border-radius:var(--r-md);padding:12px 14px}

.view{display:none;animation:fadeIn .2s ease}
.view.active{display:block}
@keyframes fadeIn{from{opacity:0;transform:translateY(4px)}to{opacity:1;transform:none}}

/* Dashboard Bento 网格 */
.bento-top{display:grid;grid-template-columns:1fr 2fr;gap:14px;margin-bottom:14px}
.col-stack{display:flex;flex-direction:column;gap:12px}
.profile-card{position:relative;overflow:hidden;display:flex;align-items:center;gap:14px}
.avatar{width:54px;height:54px;border-radius:50%;background:linear-gradient(135deg,#FF9EB8,#86C3D0);color:#fff;display:flex;align-items:center;justify-content:center;position:relative;flex-shrink:0;box-shadow:0 4px 12px rgba(255,127,168,.3)}
.avatar::after{content:'';position:absolute;right:2px;bottom:2px;width:12px;height:12px;border-radius:50%;background:var(--ok);border:2px solid #fff}
.wm{position:absolute;right:8px;bottom:-8px;width:72px;height:72px;color:var(--pri-vivid);opacity:.07;transform:rotate(12deg);pointer-events:none}
.info-row{display:flex;justify-content:space-between;align-items:center;font-size:13px;padding:5px 0;border-bottom:1px dashed var(--track)}
.info-row:last-child{border-bottom:none}
.mono{font-family:var(--mono)}
.muted{color:var(--muted);font-size:12px}

/* 双环形进度仪表盘 */
.gauge-card{display:flex;align-items:center;justify-content:space-between;gap:16px}
.gauge-meta{flex:1;display:grid;grid-template-columns:1fr 1fr;gap:10px}
.metric-tile{background:var(--sub-bg);border-radius:var(--r-md);padding:10px 12px}
.metric-tile .k{font-size:11px;color:var(--muted);margin-bottom:3px}
.metric-tile .v{font-size:16px;font-weight:700;font-family:var(--mono)}
.gauges-wrap{display:flex;gap:14px;align-items:center;justify-content:center}
.gauge{position:relative;width:112px;height:112px;display:flex;align-items:center;justify-content:center}
.gauge svg{width:112px;height:112px;transform:rotate(-90deg)}
.gauge circle{fill:none;stroke-width:9;stroke-linecap:round}
.gauge .bg{stroke:var(--track)}
.gauge .fg1{stroke:#EA7D9B;transition:stroke-dashoffset .5s ease}
.gauge .fg2{stroke:#86C3D0;transition:stroke-dashoffset .5s ease}
.gauge-txt{position:absolute;text-align:center}
.gauge-txt b{display:block;font-size:18px;font-family:var(--mono)}
.gauge-txt span{font-size:11px;color:var(--muted)}

.kpi-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:12px;margin-bottom:14px}
.kpi{text-align:center;padding:16px 10px}
.kpi b{display:block;font-size:26px;font-family:var(--mono);color:var(--pri-vivid);line-height:1.15}
.kpi span{font-size:12px;color:var(--muted)}

.quote-card{text-align:center;padding:22px 20px}
.quote-txt{font-size:16px;font-style:italic;font-weight:600;margin:6px 0}
.quote-sub{font-size:12px;color:var(--pri-vivid)}

.grid-2{display:grid;grid-template-columns:1fr 1fr;gap:14px}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
input[type=text],input[type=password],input[type=date],select{width:100%;height:42px;padding:0 13px;border:1px solid var(--glass-bd);border-radius:var(--r-md);background:var(--sub-bg);color:var(--ink);font-size:13px;outline:none;transition:.15s}
input:focus,select:focus{border-color:var(--pri);box-shadow:0 0 0 3px var(--pri-soft)}
input[type=range]{flex:1;accent-color:var(--pri-vivid);cursor:pointer}
.btn{border:none;border-radius:var(--r-full);padding:8px 15px;font-size:13px;font-weight:600;cursor:pointer;background:linear-gradient(135deg,var(--pri),var(--pri-vivid));color:#fff;box-shadow:var(--shadow-pri);transition:.15s;display:inline-flex;align-items:center;justify-content:center;gap:6px}
.btn:hover{filter:brightness(1.06)}
.btn.sec{background:var(--sub-bg);color:var(--ink);box-shadow:none;border:1px solid var(--glass-bd)}
.btn.del{background:var(--danger-bg);color:var(--danger);box-shadow:none;padding:6px 11px;font-size:12px}
.btn:disabled{opacity:.5;cursor:not-allowed}
.dropzone{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:11px 14px;border:1.5px dashed var(--pri);border-radius:var(--r-md);background:var(--pri-soft);cursor:pointer;transition:.18s;margin-top:8px}
.dropzone:hover{background:rgba(255,127,168,.20)}
.dropzone .dz-t{font-size:13px;font-weight:700;color:var(--pri-vivid);display:flex;align-items:center;gap:7px}
.prog{height:5px;border-radius:999px;background:var(--track);overflow:hidden;margin-top:8px;display:none}
.prog i{display:block;height:100%;width:0%;background:linear-gradient(90deg,var(--pri),var(--pri-vivid));transition:width .2s}

.toggle-row{display:flex;justify-content:space-between;align-items:center;padding:12px 14px;border-radius:var(--r-md);background:var(--sub-bg);margin-bottom:10px;gap:12px}
.toggle-hd{display:flex;align-items:center;gap:7px;font-size:13px;font-weight:700}
.sw{position:relative;width:44px;height:24px;display:inline-block;flex-shrink:0}
.sw input{opacity:0;width:0;height:0}
.sw i{position:absolute;inset:0;background:var(--subtle);border-radius:999px;cursor:pointer;transition:.2s}
.sw i::before{content:'';position:absolute;width:18px;height:18px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.2s}
.sw input:checked+i{background:var(--pri-vivid)}
.sw input:checked+i::before{transform:translateX(20px)}

.item{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:10px 12px;border-radius:var(--r-md);background:var(--sub-bg);margin-top:8px}
.item.playing{border:1px solid var(--pri);background:var(--pri-soft)}
.item .name{font-size:13px;font-weight:600;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;flex:1;display:flex;align-items:center;gap:7px}
.pgrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(135px,1fr));gap:10px;margin-top:12px}
.pbox{position:relative;border-radius:var(--r-md);overflow:hidden;border:1px solid var(--glass-bd);background:#000;aspect-ratio:4/3}
.pbox img{width:100%;height:100%;object-fit:cover;display:block}
.pbox button{position:absolute;top:6px;right:6px;width:24px;height:24px;display:flex;align-items:center;justify-content:center;border-radius:50%;border:none;background:rgba(0,0,0,.62);color:#fff;cursor:pointer}

.canvas-wrap{display:flex;flex-direction:column;align-items:center;gap:10px}
#cardCanvas{width:100%;max-width:320px;aspect-ratio:4/3;border-radius:var(--r-md);box-shadow:0 8px 24px rgba(0,0,0,.18);border:2px solid var(--glass-bd)}
.seg-tabs{display:inline-flex;background:var(--sub-bg);padding:4px;border-radius:var(--r-full);gap:4px;flex-wrap:wrap}
.seg-tab{border:none;background:transparent;color:var(--muted);padding:6px 12px;border-radius:var(--r-full);font-size:12px;font-weight:600;cursor:pointer}
.seg-tab.active{background:var(--glass-hv);color:var(--pri-vivid);box-shadow:0 2px 6px rgba(0,0,0,.08)}

.combo{position:relative;flex:1;min-width:170px}
.drop{display:none;position:absolute;left:0;right:0;top:calc(100% + 6px);background:var(--glass-hv);backdrop-filter:blur(16px);border:1px solid var(--glass-bd);border-radius:var(--r-md);box-shadow:0 12px 32px rgba(0,0,0,.15);z-index:40;max-height:210px;overflow-y:auto;padding:6px}
.drop.open{display:block}
.drop-item{padding:8px 10px;border-radius:8px;font-size:13px;cursor:pointer;display:flex;justify-content:space-between;align-items:center}
.drop-item:hover{background:var(--pri-soft)}

.modal-bg{display:none;position:fixed;inset:0;background:rgba(15,18,24,.45);backdrop-filter:blur(6px);z-index:99;align-items:center;justify-content:center;padding:16px}
.modal-bg.open{display:flex}
.modal{background:var(--glass-hv);backdrop-filter:blur(20px);border:1px solid var(--glass-bd);border-radius:20px;max-width:560px;width:100%;max-height:84vh;overflow-y:auto;padding:20px 22px;box-shadow:0 20px 50px rgba(0,0,0,.22)}
.modal ul{padding-left:18px;font-size:13px;line-height:1.8;color:var(--ink);margin:6px 0 0}
.guide-sec{margin-top:14px;padding-top:12px;border-top:1px dashed var(--line)}
.guide-sec:first-of-type{margin-top:8px;padding-top:0;border-top:none}
.guide-sec h4{font-size:13px;font-weight:700;color:var(--pri-vivid);margin:0 0 6px;display:flex;align-items:center;gap:6px}
.guide-grid{display:grid;grid-template-columns:1fr 1fr;gap:6px;margin-top:6px}
.guide-chip{background:var(--pri-soft);border:1px solid var(--glass-bd);border-radius:10px;padding:7px 9px;font-size:12px;line-height:1.5}
.guide-chip b{color:var(--pri-vivid);display:block;font-size:12px;margin-bottom:1px}
@media(max-width:520px){.guide-grid{grid-template-columns:1fr}}
.toast{position:fixed;bottom:84px;left:50%;transform:translateX(-50%) translateY(20px);background:rgba(17,24,28,.9);color:#fff;padding:9px 18px;border-radius:var(--r-full);font-size:13px;font-weight:600;opacity:0;pointer-events:none;transition:.25s;z-index:120}
.toast.show{opacity:1;transform:translateX(-50%) translateY(0)}

.m-tabbar{display:none}
.m-only{display:none}

/* 移动端专属隔离布局 (< 768px) */
@media (max-width:767px){
  .sidebar{display:none}
  .pc-only{display:none !important}
  .m-only{display:inline-flex}
  .main{padding:10px 12px 92px}
  .topbar{height:46px;padding:0 12px;margin-bottom:12px}
  .bento-top{grid-template-columns:1fr}
  .gauge-card{flex-direction:column;align-items:stretch}
  .kpi-grid{grid-template-columns:repeat(2,1fr);gap:10px}
  .grid-2{grid-template-columns:1fr}
  .m-tabbar{
    display:flex;position:fixed;left:10px;right:10px;bottom:calc(10px + env(safe-area-inset-bottom));
    height:62px;z-index:50;border-radius:22px;
    background:var(--glass-hv);backdrop-filter:blur(20px);
    border:1px solid var(--glass-bd);box-shadow:0 8px 28px rgba(17,24,28,.14);
    padding:4px 6px;justify-content:space-around;align-items:center
  }
  .m-tab{flex:1;border:none;background:transparent;color:var(--muted);display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px;height:100%;border-radius:16px;font-size:11px;font-weight:600;cursor:pointer;transition:.18s}
  .m-tab.active{background:var(--pri-soft);color:var(--pri-vivid)}
}
</style>
</head>
<body>
<!-- 统一 Lucide 风格矢量 SVG 图标集 (零外链、零 Emoji) -->
<svg style="display:none" xmlns="http://www.w3.org/2000/svg">
  <symbol id="i-home" viewBox="0 0 24 24"><path d="M3 10.5 12 3l9 7.5"/><path d="M5 9.5V20a1 1 0 0 0 1 1h12a1 1 0 0 0 1-1V9.5"/><path d="M9 21v-6h6v6"/></symbol>
  <symbol id="i-image" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="16" rx="2.5"/><circle cx="8.5" cy="9.5" r="1.5"/><path d="m21 15-4.5-4.5L6 20"/></symbol>
  <symbol id="i-music" viewBox="0 0 24 24"><path d="M9 18V5l12-2v13"/><circle cx="6" cy="18" r="3"/><circle cx="18" cy="16" r="3"/></symbol>
  <symbol id="i-tv" viewBox="0 0 24 24"><rect x="2" y="7" width="20" height="14" rx="2.5"/><path d="m17 2-5 5-5-5"/></symbol>
  <symbol id="i-settings" viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9c.26.6.85 1 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></symbol>
  <symbol id="i-moon" viewBox="0 0 24 24"><path d="M21 12.8A9 9 0 1 1 11.2 3a7 7 0 0 0 9.8 9.8z"/></symbol>
  <symbol id="i-sun" viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M6.34 17.66l-1.41 1.41M19.07 4.93l-1.41 1.41"/></symbol>
  <symbol id="i-book" viewBox="0 0 24 24"><path d="M2 4h7a4 4 0 0 1 4 4v13a3 3 0 0 0-3-3H2z"/><path d="M22 4h-7a4 4 0 0 0-4 4v13a3 3 0 0 1 3-3h8z"/></symbol>
  <symbol id="i-heart" viewBox="0 0 24 24"><path d="M19 14c1.49-1.46 3-3.21 3-5.5A5.5 5.5 0 0 0 16.5 3c-1.76 0-3 .5-4.5 2-1.5-1.5-2.74-2-4.5-2A5.5 5.5 0 0 0 2 8.5c0 2.3 1.5 4.05 3 5.5l7 7Z"/></symbol>
  <symbol id="i-clock" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3.5 2"/></symbol>
  <symbol id="i-sparkle" viewBox="0 0 24 24"><path d="m12 3 1.9 5.1L19 10l-5.1 1.9L12 17l-1.9-5.1L5 10l5.1-1.9Z"/><path d="M19 16l.8 2.2L22 19l-2.2.8L19 22l-.8-2.2L16 19l2.2-.8Z"/></symbol>
  <symbol id="i-play" viewBox="0 0 24 24"><polygon points="6 4 20 12 6 20 6 4"/></symbol>
  <symbol id="i-prev" viewBox="0 0 24 24"><polygon points="19 20 9 12 19 4 19 20"/><line x1="5" y1="19" x2="5" y2="5"/></symbol>
  <symbol id="i-next" viewBox="0 0 24 24"><polygon points="5 4 15 12 5 20 5 4"/><line x1="19" y1="5" x2="19" y2="19"/></symbol>
  <symbol id="i-stop" viewBox="0 0 24 24"><rect x="6" y="6" width="12" height="12" rx="2"/></symbol>
  <symbol id="i-vol" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M15.5 8.5a5 5 0 0 1 0 7"/><path d="M19 5a9.5 9.5 0 0 1 0 14"/></symbol>
  <symbol id="i-bell" viewBox="0 0 24 24"><path d="M18 8A6 6 0 0 0 6 8c0 7-3 9-3 9h18s-3-2-3-9"/><path d="M13.73 21a2 2 0 0 1-3.46 0"/></symbol>
  <symbol id="i-knob" viewBox="0 0 24 24"><circle cx="12" cy="12" r="8"/><path d="M12 12 16 8"/></symbol>
  <symbol id="i-cloud" viewBox="0 0 24 24"><path d="M17.5 19H7a5 5 0 0 1-.5-9.97A6.5 6.5 0 0 1 19 10.5a4.25 4.25 0 0 1-1.5 8.5Z"/></symbol>
  <symbol id="i-wifi" viewBox="0 0 24 24"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></symbol>
  <symbol id="i-lock" viewBox="0 0 24 24"><rect x="4" y="11" width="16" height="10" rx="2"/><path d="M8 11V7a4 4 0 0 1 8 0v4"/></symbol>
  <symbol id="i-unlock" viewBox="0 0 24 24"><rect x="4" y="11" width="16" height="10" rx="2"/><path d="M8 11V7a4 4 0 0 1 7.6-1.6"/></symbol>
  <symbol id="i-refresh" viewBox="0 0 24 24"><path d="M21 12a9 9 0 1 1-2.64-6.36"/><polyline points="21 3 21 9 15 9"/></symbol>
  <symbol id="i-send" viewBox="0 0 24 24"><line x1="22" y1="2" x2="11" y2="13"/><polygon points="22 2 15 22 11 13 2 9 22 2"/></symbol>
  <symbol id="i-upload" viewBox="0 0 24 24"><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/><polyline points="17 8 12 3 7 8"/><line x1="12" y1="3" x2="12" y2="15"/></symbol>
  <symbol id="i-trash" viewBox="0 0 24 24"><polyline points="3 6 5 6 21 6"/><path d="M19 6l-1 14a2 2 0 0 1-2 2H8a2 2 0 0 1-2-2L5 6"/><path d="M10 11v6M14 11v6"/></symbol>
  <symbol id="i-close" viewBox="0 0 24 24"><line x1="18" y1="6" x2="6" y2="18"/><line x1="6" y1="6" x2="18" y2="18"/></symbol>
  <symbol id="i-power" viewBox="0 0 24 24"><path d="M18.36 6.64a9 9 0 1 1-12.73 0"/><line x1="12" y1="2" x2="12" y2="12"/></symbol>
  <symbol id="i-repeat" viewBox="0 0 24 24"><polyline points="17 1 21 5 17 9"/><path d="M3 11V9a4 4 0 0 1 4-4h14"/><polyline points="7 23 3 19 7 15"/><path d="M21 13v2a4 4 0 0 1-4 4H3"/></symbol>
  <symbol id="i-remote" viewBox="0 0 24 24"><rect x="6" y="2" width="12" height="20" rx="3"/><circle cx="12" cy="8" r="2"/><line x1="10" y1="14" x2="14" y2="14"/><line x1="10" y1="18" x2="14" y2="18"/></symbol>
  <symbol id="i-card" viewBox="0 0 24 24"><rect x="2" y="4" width="20" height="16" rx="2.5"/><path d="m2 7 10 6 10-6"/></symbol>
  <symbol id="i-edit" viewBox="0 0 24 24"><path d="M12 20h9"/><path d="M16.5 3.5a2.12 2.12 0 1 1 3 3L7 19l-4 1 1-4Z"/></symbol>
</svg>

<div class="orbs"><div class="orb orb1"></div><div class="orb orb2"></div><div class="orb orb3"></div></div>

<div class="shell">
  <!-- PC 端独立左侧导航栏 -->
  <aside class="sidebar">
    <div class="brand">
      <div class="brand-bar"></div>
      <div class="brand-title">LoveTV</div>
      <span class="brand-ver" id="sVer">v1.2</span>
    </div>
    <nav class="nav-list">
      <button class="nav-item active" data-tab="home" onclick="go('home')"><svg class="ic ic-lg"><use href="#i-home"/></svg>概览仪表盘<i class="nav-dot"></i></button>
      <button class="nav-item" data-tab="photos" onclick="go('photos')"><svg class="ic ic-lg"><use href="#i-image"/></svg>相册与情话卡<i class="nav-dot"></i></button>
      <button class="nav-item" data-tab="music" onclick="go('music')"><svg class="ic ic-lg"><use href="#i-music"/></svg>音乐电台<i class="nav-dot"></i></button>
      <button class="nav-item" data-tab="display" onclick="go('display')"><svg class="ic ic-lg"><use href="#i-tv"/></svg>屏幕与天气<i class="nav-dot"></i></button>
      <button class="nav-item" data-tab="system" onclick="go('system')"><svg class="ic ic-lg"><use href="#i-settings"/></svg>网络与云OTA<i class="nav-dot"></i></button>
    </nav>
    <div class="side-foot">
      <button class="pill-btn" onclick="toggleTheme()"><svg class="ic"><use href="#i-moon"/></svg>切换深浅主题</button>
      <button class="pill-btn danger" onclick="openGuide(true)"><svg class="ic"><use href="#i-book"/></svg>使用教程</button>
    </div>
  </aside>

  <!-- 主内容区 -->
  <main class="main">
    <header class="topbar">
      <div class="top-left">
        <svg class="ic ic-lg ic-pri m-only"><use href="#i-tv"/></svg>
        <span class="top-title" id="pageTitle">概览仪表盘</span>
      </div>
      <div class="top-ch pc-only" id="topCh">
        <button class="ch-chip" onclick="setCh(0)">相册</button>
        <button class="ch-chip" onclick="setCh(1)">纪念日</button>
        <button class="ch-chip" onclick="setCh(2)">时钟天气</button>
        <button class="ch-chip" onclick="setCh(3)">咖啡馆</button>
        <button class="ch-chip" onclick="setCh(4)">待办</button>
        <button class="ch-chip" onclick="setCh(5)">番茄钟</button>
      </div>
      <div class="row m-only" style="gap:6px">
        <button class="btn sec" style="padding:6px 9px" onclick="toggleTheme()" aria-label="切换主题"><svg class="ic"><use href="#i-moon"/></svg></button>
        <button class="btn sec" style="padding:6px 9px" onclick="openGuide(true)" aria-label="教程"><svg class="ic"><use href="#i-book"/></svg></button>
      </div>
    </header>

    <!-- 1. 概览仪表盘 -->
    <section class="view active" id="v-home">
      <div class="bento-top">
        <div class="col-stack">
          <div class="card profile-card">
            <div class="avatar"><svg class="ic ic-xl"><use href="#i-tv"/></svg></div>
            <div style="min-width:0">
              <div style="font-size:16px;font-weight:800">复古迷你小电视</div>
              <div class="muted mono" id="hVer">ESP32-S3 · v1.2.2</div>
              <div class="muted" id="hNowPlay" style="margin-top:3px;color:var(--pri-vivid)">空闲待机中</div>
            </div>
            <svg class="wm"><use href="#i-heart"/></svg>
          </div>
          <div class="card">
            <div class="info-row"><span class="muted">局域网地址</span><span class="mono" id="hIp">-</span></div>
            <div class="info-row"><span class="muted">Wi-Fi 信号</span><span class="mono" id="hRssi">-</span></div>
            <div class="info-row"><span class="muted">已运行时间</span><span class="mono" id="hUp">-</span></div>
            <div class="info-row"><span class="muted">当前频道 / 旋钮</span><span class="mono" id="hChKnob">-</span></div>
          </div>
        </div>

        <div class="card gauge-card">
          <div class="gauge-meta">
            <div class="metric-tile"><div class="k">闪存空间</div><div class="v" id="mFlash">-</div></div>
            <div class="metric-tile"><div class="k">实时天气</div><div class="v" id="mWeather">--°C</div></div>
            <div class="metric-tile"><div class="k">当前音量</div><div class="v" id="mVol">45%</div></div>
            <div class="metric-tile"><div class="k">屏幕亮度</div><div class="v" id="mBri">85%</div></div>
          </div>
          <div class="gauges-wrap">
            <div class="gauge">
              <svg viewBox="0 0 100 100"><circle class="bg" cx="50" cy="50" r="40"/><circle class="fg1" id="gFlash" cx="50" cy="50" r="40" stroke-dasharray="251.3" stroke-dashoffset="251.3"/></svg>
              <div class="gauge-txt"><b id="gFlashTxt">0%</b><span>闪存占用</span></div>
            </div>
            <div class="gauge">
              <svg viewBox="0 0 100 100"><circle class="bg" cx="50" cy="50" r="40"/><circle class="fg2" id="gRam" cx="50" cy="50" r="40" stroke-dasharray="251.3" stroke-dashoffset="251.3"/></svg>
              <div class="gauge-txt"><b id="gRamTxt">0%</b><span>内存占用</span></div>
            </div>
          </div>
        </div>
      </div>

      <div class="kpi-grid">
        <div class="card kpi"><b id="kDays">520</b><span>在一起天数</span></div>
        <div class="card kpi"><b id="kPhotos">0</b><span>珍藏照片</span></div>
        <div class="card kpi"><b id="kMusic">0</b><span>电台曲目</span></div>
        <div class="card kpi"><b id="kTemp">--°</b><span id="kCity">天气未同步</span></div>
      </div>

      <div class="card" style="margin-bottom:14px">
        <div class="card-hd">
          <h3><svg class="ic ic-pri"><use href="#i-tv"/></svg>小电视实时同屏</h3>
          <div class="row" style="gap:6px">
            <button class="btn sec" style="padding:5px 10px;font-size:12px" onclick="snapScreen()">刷新一帧</button>
            <button class="btn" id="liveBtn" style="padding:5px 10px;font-size:12px" onclick="toggleLiveScreen()">开启实时同屏</button>
          </div>
        </div>
        <div style="display:flex;justify-content:center;padding:4px 0">
          <div style="background:#2b1b15;padding:10px;border-radius:16px;border:3px solid var(--border);box-shadow:0 8px 24px rgba(90,58,46,.14);max-width:348px;width:100%">
            <img id="tvMirror" src="/api/screen.bmp" alt="LoveTV Live Screen" style="width:100%;aspect-ratio:4/3;border-radius:8px;display:block;background:#fbf4ee;image-rendering:pixelated">
          </div>
        </div>
      </div>

      <div class="card" style="margin-bottom:14px">
        <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-remote"/></svg>快捷遥控</h3><span class="muted">一键切台与播放控制</span></div>
        <div class="row" style="justify-content:space-between">
          <div class="row">
            <button class="btn sec" onclick="setCh(0)"><svg class="ic"><use href="#i-image"/></svg>相册</button>
            <button class="btn sec" onclick="setCh(1)"><svg class="ic"><use href="#i-heart"/></svg>纪念日</button>
            <button class="btn sec" onclick="setCh(2)"><svg class="ic"><use href="#i-clock"/></svg>时钟</button>
            <button class="btn sec" onclick="setCh(3)"><svg class="ic"><use href="#i-sparkle"/></svg>咖啡馆</button>
            <button class="btn sec" onclick="setCh(4)"><svg class="ic"><use href="#i-card"/></svg>待办</button>
            <button class="btn sec" onclick="setCh(5)"><svg class="ic"><use href="#i-clock"/></svg>番茄钟</button>
          </div>
          <div class="row">
            <button class="btn" onclick="ctrl('toggle')"><svg class="ic"><use href="#i-play"/></svg>播放/暂停</button>
            <button class="btn sec" onclick="ctrl('next')"><svg class="ic"><use href="#i-next"/></svg>下一首</button>
            <button class="btn sec" onclick="toggleSleep()"><svg class="ic"><use href="#i-power"/></svg>息屏/亮屏</button>
          </div>
        </div>
        <div class="row" style="margin-top:10px">
          <span class="muted row" style="gap:5px"><svg class="ic"><use href="#i-sun"/></svg>夜灯</span>
          <div class="seg-tabs" id="lampTabs">
            <button class="seg-tab active" data-l="0" onclick="setLamp(0)">关闭</button>
            <button class="seg-tab" data-l="1" onclick="setLamp(1)">暖黄夜灯</button>
            <button class="seg-tab" data-l="2" onclick="setLamp(2)">樱花粉</button>
            <button class="seg-tab" data-l="3" onclick="setLamp(3)">亮白手电</button>
          </div>
        </div>
      </div>

      <div class="card" style="margin-bottom:14px">
        <div class="card-hd">
          <h3><svg class="ic ic-pri"><use href="#i-card"/></svg>待办手账 (CH 05)</h3>
          <span class="muted mono" id="todoStat">0 / 0 已完成</span>
        </div>
        <div class="row" style="margin-bottom:10px">
          <input type="text" id="todoIn" placeholder="写一条今天的待办（支持中文）..." style="flex:1" onkeydown="if(event.key==='Enter')addTodo()">
          <button class="btn" onclick="addTodo()">添加并同步</button>
        </div>
        <div id="todoList" class="col-stack" style="gap:7px"></div>
        <canvas id="todoCanvas" width="320" height="240" style="display:none"></canvas>
      </div>

      <div class="card" style="margin-bottom:14px">
        <div class="card-hd">
          <h3><svg class="ic ic-pri"><use href="#i-clock"/></svg>咖啡馆番茄钟 (CH 06)</h3>
          <span class="muted mono" id="pomoStat">今日完成 0 次</span>
        </div>
        <div class="row" style="justify-content:space-between;flex-wrap:wrap;gap:10px">
          <div class="row" style="gap:10px">
            <b class="mono" id="pomoTime" style="font-size:28px;color:var(--pri-vivid)">25:00</b>
            <span class="muted" id="pomoPhase" style="font-size:12px">专注中 · 暂停</span>
          </div>
          <div class="row" style="gap:6px">
            <button class="btn" id="pomoBtn" onclick="pomoAct('toggle')">开始专注</button>
            <button class="btn sec" onclick="pomoAct('reset')">重置</button>
            <button class="btn sec" onclick="pomoAct('25')">25分</button>
            <button class="btn sec" onclick="pomoAct('50')">50分</button>
            <button class="btn sec" onclick="pomoAct('5')">休5分</button>
          </div>
        </div>
        <div class="row" style="gap:6px;margin-top:10px;padding-top:10px;border-top:1px dashed var(--line);flex-wrap:wrap">
          <span class="muted" style="font-size:12px">自定义时长：</span>
          <input type="number" id="pomoCustom" min="1" max="90" value="25" style="width:74px;padding:6px 8px">
          <span class="muted" style="font-size:12px">分钟</span>
          <button class="btn sec" style="padding:6px 12px;font-size:12px" onclick="pomoSetCustom(0)">设为专注</button>
          <button class="btn sec" style="padding:6px 12px;font-size:12px" onclick="pomoSetCustom(1)">设为休息</button>
        </div>
      </div>

      <div class="card quote-card">
        <div style="font-size:22px;color:var(--pri);opacity:.6">❝</div>
        <div class="quote-txt" id="qNote">你是我最特别的人</div>
        <div class="quote-sub" id="qDate">— Since 2024-05-20 —</div>
      </div>
    </section>

    <!-- 2. 相册与情话卡片工坊 -->
    <section class="view" id="v-photos">
      <div class="grid-2">
        <div class="card">
          <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-card"/></svg>拍立得 / 中文情话卡片</h3><span class="muted">支持任意中文排版</span></div>
          <div class="canvas-wrap">
            <canvas id="cardCanvas" width="320" height="240"></canvas>
            <div class="seg-tabs" id="tplTabs">
              <button class="seg-tab active" onclick="setTpl(0,this)">樱花情书</button>
              <button class="seg-tab" onclick="setTpl(1,this)">复古拍立得</button>
              <button class="seg-tab" onclick="setTpl(2,this)">深夜电台</button>
              <button class="seg-tab" onclick="setTpl(3,this)">奶油手账</button>
            </div>
          </div>
          <div class="col-stack" style="margin-top:12px">
            <input type="text" id="cTitle" value="致最特别的你" placeholder="主标题（支持中文）" oninput="drawCard()">
            <input type="text" id="cSub" value="今天也要开心哦，想你啦" placeholder="副文案 / 悄悄话" oninput="drawCard()">
            <div class="row">
              <input type="file" id="cBg" accept="image/*" style="flex:1;font-size:12px" onchange="loadCardImg(this)">
              <button class="btn" id="cSendBtn" onclick="sendCard()"><svg class="ic"><use href="#i-send"/></svg>推送到小电视</button>
            </div>
          </div>
        </div>

        <div class="card">
          <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-image"/></svg>普通照片上传</h3><span class="muted">自动裁剪为 320×240</span></div>
          <input type="file" id="pFile" accept="image/*" multiple style="display:none" onchange="upPhotos()">
          <div class="dropzone" onclick="$('pFile').click()">
            <span class="dz-t"><svg class="ic"><use href="#i-upload"/></svg>点击选择照片（支持多选，选完自动上传）</span>
            <span class="muted">JPG / PNG</span>
          </div>
          <div class="muted" id="pSt" style="margin-top:8px;color:var(--pri-vivid)"></div>
          <div class="pgrid" id="pGrid"></div>
        </div>
      </div>
    </section>

    <!-- 3. 音乐电台 -->
    <section class="view" id="v-music">
      <!-- 统一混合播放队列（本地 + 云端 + 电台无缝连播 + 后台预缓冲） -->
      <div class="card" style="margin-bottom:14px">
        <div class="card-hd">
          <h3><svg class="ic ic-pri"><use href="#i-music"/></svg>当前播放队列 <span class="muted mono" id="qCount">(0)</span></h3>
          <div class="row">
            <span class="muted" id="qPfBadge" style="font-size:12px">支持本地+云端+电台混排</span>
            <button class="btn sec" style="padding:5px 10px;font-size:12px" onclick="qAct('clear')">清空</button>
          </div>
        </div>
        <div id="qList" style="max-height:200px;overflow-y:auto"></div>
      </div>

      <!-- 专属云歌单独立卡片 (一站式查看、压缩上传、删除、极速播!) -->
      <div class="card" style="margin-bottom:14px">
        <div class="card-hd">
          <h3><svg class="ic ic-pri"><use href="#i-cloud"/></svg>我的专属云歌单</h3>
          <div class="row">
            <button class="btn sec" style="padding:5px 10px;font-size:12px" onclick="qAddAllCloud()">全部加队列</button>
            <button class="btn sec" style="padding:5px 10px;font-size:12px" onclick="loadCloudList()"><svg class="ic" style="width:13px;height:13px"><use href="#i-refresh"/></svg>刷新</button>
            <button class="btn sec" style="padding:5px 10px;font-size:12px" onclick="toggleCloudUp()"><svg class="ic" style="width:13px;height:13px"><use href="#i-upload"/></svg>传云歌</button>
          </div>
        </div>
        <div class="row" style="margin-bottom:8px">
          <input type="text" id="musicApi" style="flex:1" placeholder="自建云端音乐 API 地址 (如 https://your-music-worker.com)">
          <button class="btn sec" onclick="saveMusicApi()">保存接口</button>
        </div>
        <!-- 折叠式一站式云端传歌面板 (自动 96kbps 单声道压缩，支持 MP3/FLAC/WAV/M4A) -->
        <div id="cloudUpBox" class="sub-box" style="display:none;margin-bottom:10px">
          <div class="row" style="margin-bottom:8px">
            <input type="password" id="cloudPin" style="flex:1" placeholder="输入云歌单管理口令 (仅保存在本机浏览器)" oninput="localStorage.setItem('ltv_cpin',this.value)">
          </div>
          <label class="row muted" style="margin-bottom:8px;cursor:pointer">
            <input type="checkbox" id="cloudComp" checked>
            <span>小喇叭专属优化（32kHz 64kbps + 160Hz防破音 + 人声增强，10MB → ~1.5MB）</span>
          </label>
          <input type="file" id="cloudFiles" accept=".mp3,.flac,.wav,.m4a,.ogg,audio/*" multiple style="display:none" onchange="uploadCloudSongs()">
          <div class="dropzone" id="cloudUpBtn" onclick="$('cloudFiles').click()">
            <span class="dz-t"><svg class="ic"><use href="#i-upload"/></svg>点击选择音频批量传云歌单（选完自动压缩上传）</span>
            <span class="muted">1GB 云空间</span>
          </div>
          <div class="prog" id="cloudProg"><i></i></div>
        </div>
        <div class="muted" id="cloudSt" style="color:var(--pri-vivid);margin-bottom:6px"></div>
        <div id="cloudList" style="max-height:240px;overflow-y:auto"></div>
      </div>

      <!-- 在线发现：搜免费曲库 & 全球/华语电台 -->
      <div class="card" style="margin-bottom:14px">
        <div class="card-hd">
          <h3><svg class="ic ic-pri"><use href="#i-wifi"/></svg>在线搜歌 & 网络电台</h3>
          <div class="seg-tabs" id="sTypeTabs">
            <button class="seg-tab active" data-t="song" onclick="setSearchType('song',this)">搜歌曲</button>
            <button class="seg-tab" data-t="radio" onclick="setSearchType('radio',this)">搜电台</button>
          </div>
        </div>
        <div class="row" style="margin-bottom:10px">
          <button class="btn sec" onclick="searchOnline('lofi')">Lo-Fi</button>
          <button class="btn sec" onclick="searchOnline('piano')">治愈钢琴</button>
          <button class="btn sec" onclick="searchOnline('jazz')">复古爵士</button>
          <button class="btn sec" onclick="searchOnline('chinese')">华语/中文</button>
          <button class="btn sec" onclick="searchOnline('chill')">轻音乐</button>
        </div>
        <div class="row" style="margin-bottom:8px">
          <input type="text" id="radioQ" style="flex:1" placeholder="输入歌名、歌手或电台关键词回车搜索..." onkeydown="if(event.key==='Enter')searchOnline()">
          <button class="btn" onclick="searchOnline()">搜索</button>
        </div>
        <div id="radioRes" style="max-height:220px;overflow-y:auto;margin-bottom:8px"></div>
        <div class="row">
          <input type="text" id="radioUrl" style="flex:1" placeholder="或直接粘贴任意 http/https MP3 直链播放">
          <button class="btn sec" onclick="qAddCustomUrl()">+队列</button>
          <button class="btn sec" onclick="playCustomRadio()"><svg class="ic"><use href="#i-play"/></svg>播直链</button>
        </div>
      </div>

      <div class="card" style="margin-bottom:14px">
        <div class="card-hd">
          <h3><svg class="ic ic-pri"><use href="#i-music"/></svg>正在播放 & 本地歌单</h3>
          <div class="row">
            <button class="btn sec" style="padding:5px 10px;font-size:12px" onclick="qAddAllLocal()">本地全部加队列</button>
            <span class="mono muted" id="mState">已停止</span>
          </div>
        </div>
        <div class="sub-box" style="margin-bottom:12px">
          <div style="font-size:16px;font-weight:700;margin-bottom:10px" id="mTrackName">未在播放</div>
          <div class="row" style="margin-bottom:12px">
            <button class="btn sec" onclick="ctrl('prev')"><svg class="ic"><use href="#i-prev"/></svg>上一首</button>
            <button class="btn" onclick="ctrl('toggle')"><svg class="ic"><use href="#i-play"/></svg>播放 / 暂停</button>
            <button class="btn sec" onclick="ctrl('next')"><svg class="ic"><use href="#i-next"/></svg>下一首</button>
            <button class="btn sec" onclick="ctrl('stop')"><svg class="ic"><use href="#i-stop"/></svg>停止</button>
            <button class="btn sec" onclick="ctrl('beep')"><svg class="ic"><use href="#i-bell"/></svg>测音</button>
          </div>
          <div class="row">
            <span class="muted row" style="gap:5px"><svg class="ic"><use href="#i-vol"/></svg>音量</span>
            <input type="range" id="volRange" min="0" max="100" value="45" oninput="volTxt.textContent=this.value+'%'" onchange="setVol(this.value)">
            <span class="mono" id="volTxt" style="width:40px;text-align:right">45%</span>
          </div>
          <div class="row" style="margin-top:10px">
            <span class="muted row" style="gap:5px"><svg class="ic"><use href="#i-repeat"/></svg>连播</span>
            <div class="seg-tabs" id="modeTabs">
              <button class="seg-tab active" data-m="seq" onclick="setPlayMode('seq')">列表循环</button>
              <button class="seg-tab" data-m="one" onclick="setPlayMode('one')">单曲循环</button>
              <button class="seg-tab" data-m="rand" onclick="setPlayMode('rand')">随机播放</button>
              <button class="seg-tab" data-m="once" onclick="setPlayMode('once')">单次播放</button>
            </div>
          </div>
          <div class="row" style="margin-top:10px">
            <span class="muted row" style="gap:5px"><svg class="ic"><use href="#i-music"/></svg>音效</span>
            <div class="seg-tabs" id="eqTabs">
              <button class="seg-tab" data-e="0" onclick="setEq(0)">原声</button>
              <button class="seg-tab active" data-e="1" onclick="setEq(1)">暖音人声</button>
              <button class="seg-tab" data-e="2" onclick="setEq(2)">复古电台</button>
              <button class="seg-tab" data-e="3" onclick="setEq(3)">饱满低音</button>
            </div>
          </div>
        </div>
        <input type="file" id="mFile" accept=".mp3,.flac,.wav,.m4a,.ogg,audio/*" multiple style="display:none" onchange="upMusic()">
        <div class="dropzone" id="mUpBtn" onclick="$('mFile').click()">
          <span class="dz-t"><svg class="ic"><use href="#i-upload"/></svg>点击选择音频传到本地（自动 64k 优化 · 支持多选）</span>
          <span class="muted mono" id="mFreeTxt">本地剩余 -</span>
        </div>
        <div class="prog" id="mProg"><i></i></div>
        <div class="muted" id="mSt" style="margin-top:6px;color:var(--pri-vivid)"></div>
        <div id="mList" style="margin-top:10px"></div>
      </div>
    </section>

    <!-- 4. 屏幕、纪念日与天气 -->
    <section class="view" id="v-display">
      <div class="grid-2">
        <div class="card">
          <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-tv"/></svg>屏幕与旋钮设置</h3><button class="btn sec" style="padding:5px 10px;font-size:12px" onclick="reinitScreen()"><svg class="ic" style="width:13px;height:13px"><use href="#i-refresh"/></svg>重置屏幕</button></div>
          <div class="sub-box" style="margin-bottom:12px">
            <div class="row">
              <span class="muted row" style="gap:5px"><svg class="ic"><use href="#i-sun"/></svg>背光亮度</span>
              <input type="range" id="briRange" min="10" max="100" value="85" oninput="briTxt.textContent=this.value+'%'" onchange="saveDisplay()">
              <span class="mono" id="briTxt" style="width:40px;text-align:right">85%</span>
            </div>
          </div>
          <div class="toggle-row">
            <div><div class="toggle-hd"><svg class="ic ic-pri"><use href="#i-moon"/></svg>夜间自动护眼</div><div class="muted">23:00–07:00 自动降至 15% 柔和亮度</div></div>
            <label class="sw"><input type="checkbox" id="swNight" onchange="saveDisplay()"><i></i></label>
          </div>
          <div class="toggle-row">
            <div><div class="toggle-hd"><svg class="ic ic-pri"><use href="#i-power"/></svg>一键息屏休眠</div><div class="muted">也可长按机身 K0 黑键 1 秒随时开关</div></div>
            <label class="sw"><input type="checkbox" id="swOff" onchange="saveDisplay()"><i></i></label>
          </div>
          <div class="toggle-row">
            <div><div class="toggle-hd"><svg class="ic ic-pri"><use href="#i-knob"/></svg>大旋钮默认模式</div><div class="muted">短按大旋钮顺次切换；切歌模式下双击旋钮切循环模式</div></div>
            <div class="seg-tabs" id="knobTabs">
              <button class="seg-tab active" data-k="0" onclick="setKnobMode(0)">切台</button>
              <button class="seg-tab" data-k="1" onclick="setKnobMode(1)">翻相册</button>
              <button class="seg-tab" data-k="2" onclick="setKnobMode(2)">音量</button>
              <button class="seg-tab" data-k="3" onclick="setKnobMode(3)">亮度</button>
              <button class="seg-tab" data-k="4" onclick="setKnobMode(4)">切歌</button>
            </div>
          </div>
          <div class="toggle-row">
            <div><div class="toggle-hd"><svg class="ic ic-pri"><use href="#i-image"/></svg>相册轮播间隔</div><div class="muted">选「定格」可一直停留展示当前合照或情话卡片</div></div>
            <div class="seg-tabs" id="slideTabs">
              <button class="seg-tab" data-s="5" onclick="setSlide(5)">5秒</button>
              <button class="seg-tab active" data-s="10" onclick="setSlide(10)">10秒</button>
              <button class="seg-tab" data-s="30" onclick="setSlide(30)">30秒</button>
              <button class="seg-tab" data-s="0" onclick="setSlide(0)">定格</button>
            </div>
          </div>
          <div class="toggle-row" style="flex-wrap:wrap">
            <div><div class="toggle-hd"><svg class="ic ic-pri"><use href="#i-sparkle"/></svg>换台转场特效</div><div class="muted">点选即预览，「随机」每次换台效果不同</div></div>
            <div class="seg-tabs" id="transTabs">
              <button class="seg-tab" data-t="0" onclick="setTrans(0)">樱花帘幕</button>
              <button class="seg-tab" data-t="1" onclick="setTrans(1)">百叶窗</button>
              <button class="seg-tab" data-t="2" onclick="setTrans(2)">爱心绽放</button>
              <button class="seg-tab" data-t="3" onclick="setTrans(3)">中心展开</button>
              <button class="seg-tab" data-t="4" onclick="setTrans(4)">马赛克</button>
              <button class="seg-tab active" data-t="5" onclick="setTrans(5)">随机</button>
              <button class="seg-tab" data-t="6" onclick="setTrans(6)">关闭</button>
            </div>
          </div>
        </div>

        <div class="col-stack">
          <div class="card">
            <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-cloud"/></svg>实时天气城市</h3><span class="muted">Open-Meteo 自动同步</span></div>
            <div class="row">
              <select id="wCitySel" style="flex:1">
                <option value="Shanghai|31.23|121.47">上海 Shanghai</option>
                <option value="Beijing|39.90|116.40">北京 Beijing</option>
                <option value="Shenzhen|22.54|114.06">深圳 Shenzhen</option>
                <option value="Guangzhou|23.13|113.26">广州 Guangzhou</option>
                <option value="Hangzhou|30.27|120.15">杭州 Hangzhou</option>
                <option value="Chengdu|30.57|104.07">成都 Chengdu</option>
                <option value="Wuhan|30.59|114.31">武汉 Wuhan</option>
                <option value="Nanjing|32.06|118.80">南京 Nanjing</option>
                <option value="Xian|34.34|108.94">西安 Xi'an</option>
                <option value="Chongqing|29.56|106.55">重庆 Chongqing</option>
                <option value="Suzhou|31.30|120.59">苏州 Suzhou</option>
                <option value="Xiamen|24.48|118.09">厦门 Xiamen</option>
                <option value="Tianjin|39.13|117.20">天津 Tianjin</option>
              </select>
              <button class="btn" onclick="saveWeather()"><svg class="ic"><use href="#i-refresh"/></svg>同步天气</button>
            </div>
          </div>

          <div class="card">
            <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-heart"/></svg>纪念日与主页情话</h3></div>
            <div class="col-stack">
              <input type="date" id="lDate" value="2024-05-20">
              <input type="text" id="lNote" placeholder="写一句主页情话...">
              <button class="btn" onclick="saveLove()">保存纪念日设置</button>
            </div>
          </div>
        </div>
      </div>
    </section>

    <!-- 5. 网络与云端 OTA -->
    <section class="view" id="v-system">
      <div class="grid-2">
        <div class="card">
          <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-wifi"/></svg>家庭 2.4G Wi-Fi 配网</h3></div>
          <div class="col-stack">
            <div class="combo">
              <input type="text" id="wSsid" placeholder="点击自动扫描附近 2.4G Wi-Fi" autocomplete="off" onfocus="openWifiDrop()" oninput="filterWifi()">
              <div class="drop" id="wDrop">
                <div style="display:flex;justify-content:space-between;padding:4px 8px;font-size:11px;color:var(--muted)">
                  <span id="wDropTip">点击扫描附近网络</span>
                  <a style="color:var(--pri-vivid);cursor:pointer;font-weight:700;display:inline-flex;align-items:center;gap:4px" onclick="scanWifi(true)"><svg class="ic" style="width:12px;height:12px"><use href="#i-refresh"/></svg>重新扫描</a>
                </div>
                <div id="wList"></div>
              </div>
            </div>
            <input type="password" id="wPass" placeholder="输入 Wi-Fi 密码">
            <button class="btn" onclick="saveWifi()">保存并重启联网</button>
          </div>
        </div>

        <div class="card">
          <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-cloud"/></svg>云端一键 OTA 升级</h3><span class="mono muted" id="oCurVer">v1.2.2</span></div>
          <div class="col-stack">
            <input type="text" id="otaUrl" placeholder="https://your-ota-domain.com/version.json">
            <div class="row">
              <button class="btn" id="chkBtn" onclick="checkCloudOta()"><svg class="ic"><use href="#i-refresh"/></svg>检查云端更新</button>
              <button class="btn" id="goCloudBtn" style="display:none" onclick="startCloudOta()"><svg class="ic"><use href="#i-upload"/></svg>立即升级</button>
            </div>
            <div class="muted" id="oSt" style="color:var(--pri-vivid)"></div>
            <hr style="border:none;border-top:1px dashed var(--track);width:100%;margin:4px 0">
            <div class="muted">本地手动上传固件 (.bin)</div>
            <div class="row">
              <input type="file" id="oFile" accept=".bin" style="flex:1;font-size:12px">
              <button class="btn sec" id="oUpBtn" onclick="upOta()"><svg class="ic"><use href="#i-upload"/></svg>本地升级</button>
            </div>
          </div>
        </div>
      </div>
    </section>
  </main>
</div>

<!-- 移动端专属独立底部磨砂导航栏 (纯 SVG 语义图标) -->
<nav class="m-tabbar">
  <button class="m-tab active" data-tab="home" onclick="go('home')"><svg class="ic ic-lg"><use href="#i-home"/></svg><span>概览</span></button>
  <button class="m-tab" data-tab="photos" onclick="go('photos')"><svg class="ic ic-lg"><use href="#i-image"/></svg><span>相册</span></button>
  <button class="m-tab" data-tab="music" onclick="go('music')"><svg class="ic ic-lg"><use href="#i-music"/></svg><span>音乐</span></button>
  <button class="m-tab" data-tab="display" onclick="go('display')"><svg class="ic ic-lg"><use href="#i-tv"/></svg><span>屏幕</span></button>
  <button class="m-tab" data-tab="system" onclick="go('system')"><svg class="ic ic-lg"><use href="#i-settings"/></svg><span>设置</span></button>
</nav>

<!-- 教程弹窗 -->
<div class="modal-bg" id="guideModal" onclick="if(event.target===this)openGuide(false)">
  <div class="modal">
    <div class="card-hd"><h3><svg class="ic ic-pri"><use href="#i-book"/></svg>LoveTV 完整使用说明</h3><button class="btn sec" style="padding:5px 8px" onclick="openGuide(false)"><svg class="ic"><use href="#i-close"/></svg></button></div>

    <div class="guide-sec">
      <h4><svg class="ic ic-pri"><use href="#i-tv"/></svg>一、六大频道一览（CH 01 ~ CH 06）</h4>
      <div class="guide-grid">
        <div class="guide-chip"><b>CH 01 · 专属相册</b>轮播合照与拍立得中文情话卡，支持自定义间隔与转场特效</div>
        <div class="guide-chip"><b>CH 02 · 恋爱纪念日</b>自动统计相爱天数、周数、年数与下一个百天里程碑</div>
        <div class="guide-chip"><b>CH 03 · 时钟天气音乐</b>大号翻页时钟、实时天气、黑胶唱片与跳动音频频谱</div>
        <div class="guide-chip"><b>CH 04 · 樱花咖啡馆</b>治愈系动态樱花雨与温热咖啡杯桌面摆件画面</div>
        <div class="guide-chip"><b>CH 05 · 待办手账</b>中文 To-Do 清单，网页新增或勾选后自动同步到屏幕</div>
        <div class="guide-chip"><b>CH 06 · 咖啡馆番茄钟</b>大号翻页倒计时，支持自定义时长与结束提示音</div>
      </div>
    </div>

    <div class="guide-sec">
      <h4><svg class="ic ic-pri"><use href="#i-knob"/></svg>二、机身实体按键（免开网页也能操控）</h4>
      <ul>
        <li><b>大旋钮短按</b>：顺次切换 5 档模式（<b>CH 切台 → PIC 翻相册/调番茄 → VOL 音量 → BRI 亮度 → SONG 切歌</b>）。</li>
        <li><b>大旋钮左右拧</b>：调节当前档位；<b>任意档位按住旋钮拧</b>可直接快调音量。</li>
        <li><b>大旋钮双击</b>：在 <b>CH 06 番茄钟</b>直接开始/暂停（切到 <b>PIC</b> 档且暂停时拧旋钮，可按 <b>±5 分钟</b> 调 5~60 分）；在 <b>SONG 档</b>切循环模式（列表/单曲/随机/单次）；在 <b>CH 01 相册</b>切下一张。</li>
        <li><b>独立黑键（K0）</b>：<b>单击</b> 播放/暂停音乐；<b>双击</b> 切下一首；<b>长按 1 秒</b> 一键息屏休眠 / 点亮屏幕。</li>
      </ul>
    </div>

    <div class="guide-sec">
      <h4><svg class="ic ic-pri"><use href="#i-music"/></svg>三、网页控制台实用功能</h4>
      <ul>
        <li><b>1:1 实时同屏预览</b>：在「概览」页可随时查看小电视当前画面，调完相册、待办或番茄钟一眼确认效果。</li>
        <li><b>音乐电台与 DSP 音效</b>：支持上传本地 MP3、云端搜歌与网络电台；内置 4 档实时音效（<b>原声 / 暖音人声 / 复古电台 / 饱满低音</b>）。</li>
        <li><b>床头氛围夜灯</b>：4 档切换（<b>关闭 / 暖黄夜灯 / 樱花粉氛围 / 亮白手电</b>），开机默认关闭不刺眼。</li>
        <li><b>夜间护眼与亮度记忆</b>：开启「夜间自动降亮」后，23:00–07:00 自动降至柔和亮度；若你手动调亮，重启/升级也会记住，次日白天自动恢复护眼。</li>
        <li><b>拍立得情话卡 & 待办手账</b>：输入任意中文即可在本地渲染高清 320×240 卡片推送到电视，无需联网字体。</li>
      </ul>
    </div>

    <div class="guide-sec">
      <h4><svg class="ic ic-pri"><use href="#i-wifi"/></svg>四、联网访问与云端 OTA 升级</h4>
      <ul>
        <li><b>日常打开</b>：连上同一个 Wi-Fi 后，手机/电脑浏览器访问 <b>http://lovetv.local</b>（或开机显示的局域网 IP）。</li>
        <li><b>更换 Wi-Fi</b>：找不到已保存网络时会自动开启热点 <b>LoveTV-Setup</b>，连接后访问 <b>http://192.168.4.1</b> 重新配网。</li>
        <li><b>一键云端升级</b>：在「设置」页点「检查云端更新」即可隔空拉取最新固件，屏幕实时显示下载进度，升级后相册、音乐与设置全部保留。</li>
      </ul>
    </div>
  </div>
</div>

<div class="toast" id="toast"></div>

<script>
const $=id=>document.getElementById(id);
const TITLES={home:'概览仪表盘',photos:'相册与情话卡',music:'音乐电台',display:'屏幕与天气',system:'网络与云OTA'};
const CH_NAMES=['相册','纪念日','时钟天气','咖啡馆','待办手账','番茄钟'];
let curTab='home', curTpl=0, cardImg=null, wifiNets=[], wifiScanned=false, cloudBinUrl='', lastState={};

function toast(msg){
  const t=$('toast'); t.textContent=msg; t.classList.add('show');
  clearTimeout(window._tt); window._tt=setTimeout(()=>t.classList.remove('show'),2400);
}
function toggleTheme(){
  const d=document.documentElement.classList.toggle('dark');
  localStorage.setItem('ltv_dark',d?'1':'0');
}
if(localStorage.getItem('ltv_dark')==='1') document.documentElement.classList.add('dark');

function openGuide(o){ $('guideModal').classList.toggle('open',o); }
function go(tab){
  curTab=tab;
  document.querySelectorAll('.view').forEach(v=>v.classList.toggle('active',v.id==='v-'+tab));
  document.querySelectorAll('[data-tab]').forEach(b=>b.classList.toggle('active',b.dataset.tab===tab));
  $('pageTitle').textContent=TITLES[tab]||'LoveTV';
  if(tab==='photos') drawCard();
}

function fmtUp(s){
  const h=Math.floor(s/3600), m=Math.floor((s%3600)/60);
  return h>0?`${h}h ${m}m`:`${m}m ${s%60}s`;
}
function setGauge(id,pct){
  const c=251.3, p=Math.max(0,Math.min(100,pct||0));
  $(id).style.strokeDashoffset=(c*(1-p/100)).toFixed(1);
}

async function refresh(){
  try{
    const d=await (await fetch('/api/status')).json();
    lastState=d;
    $('sVer').textContent=d.ver;
    $('oCurVer').textContent=d.ver;
    $('hVer').textContent=`ESP32-S3 · ${d.ver}`;
    $('hIp').textContent=d.ip;
    $('hRssi').textContent=(d.rssi||0)+' dBm';
    $('hUp').textContent=fmtUp(d.uptimeSec||0);
    const km=['切台','翻相册','音量','亮度','切歌'][d.knobMode||0]||'切台';
    $('hChKnob').textContent=`CH${(d.channel||0)+1} ${CH_NAMES[d.channel||0]} / ${km}`;

    $('mFlash').textContent=`${d.usedMB}/${d.totalMB}M`;
    const freeMB=Math.max(0,(Number(d.totalMB||9.76)-Number(d.usedMB||0))).toFixed(1);
    if($('mFreeTxt')) $('mFreeTxt').textContent=`本地剩余 ${freeMB} MB`;
    $('mVol').textContent=d.vol+'%';
    $('mBri').textContent=(d.brightness||85)+'%';
    const hasW=(d.weatherTemp!==undefined && d.weatherTemp>-90);
    $('mWeather').textContent=hasW?`${Math.round(d.weatherTemp)}°C`:'--°C';
    $('kTemp').textContent=hasW?`${Math.round(d.weatherTemp)}°`:'--°';
    $('kCity').textContent=d.weatherCity||'上海';

    setGauge('gFlash',d.flashPct); $('gFlashTxt').textContent=(d.flashPct||0)+'%';
    setGauge('gRam',d.heapPct);    $('gRamTxt').textContent=(d.heapPct||0)+'%';

    if(d.loveDate){
      const days=Math.max(1,Math.floor((Date.now()-new Date(d.loveDate).getTime())/86400000));
      $('kDays').textContent=isNaN(days)?520:days;
      $('qDate').textContent=`— Since ${d.loveDate} —`;
      if(!$('lDate').dataset.edit){ $('lDate').value=d.loveDate; $('lDate').dataset.edit='1'; }
    }
    if(d.loveNote){
      $('qNote').textContent=d.loveNote;
      if(!$('lNote').dataset.edit){ $('lNote').value=d.loveNote; $('lNote').dataset.edit='1'; }
    }
    if(d.otaUrl && !$('otaUrl').value) $('otaUrl').value=d.otaUrl;
    if(d.musicApi && !$('musicApi').value){ $('musicApi').value=d.musicApi; loadCloudList(); }

    $('kPhotos').textContent=d.photos.length;
    $('kMusic').textContent=d.music.length;

    document.querySelectorAll('#topCh .ch-chip').forEach((b,i)=>b.classList.toggle('active',i===(d.channel||0)));

    const tShow=d.trackTitle||d.track||'未在播放';
    $('hNowPlay').textContent=d.playing?(d.paused?'已暂停: '+tShow:'正在播放: '+tShow):'空闲待机中';
    $('mState').textContent=d.playing?(d.paused?'已暂停':'正在播放'):'已停止';
    $('mTrackName').textContent=d.playing?tShow:'点击下方歌曲开始播放';
    if(document.activeElement!==$('volRange')){ $('volRange').value=d.vol; $('volTxt').textContent=d.vol+'%'; }
    document.querySelectorAll('#modeTabs .seg-tab').forEach(b=>b.classList.toggle('active',b.dataset.m===(d.playMode||'seq')));
    document.querySelectorAll('#eqTabs .seg-tab').forEach(b=>b.classList.toggle('active',Number(b.dataset.e)===(d.eqMode??1)));
    document.querySelectorAll('#lampTabs .seg-tab').forEach(b=>b.classList.toggle('active',Number(b.dataset.l)===(d.lampMode||0)));
    if(d.pomoRemain!==undefined){
      const mm=String(Math.floor(d.pomoRemain/60)).padStart(2,'0');
      const ss=String(d.pomoRemain%60).padStart(2,'0');
      if($('pomoTime')) $('pomoTime').textContent=`${mm}:${ss}`;
      if($('pomoStat')) $('pomoStat').textContent=`今日完成 ${d.pomoDone||0} 次`;
      if($('pomoPhase')) $('pomoPhase').textContent=(d.pomoBreak?'休息模式':'专注模式')+' · '+(d.pomoRun?'计时中':'已暂停');
      if($('pomoBtn')) $('pomoBtn').textContent=d.pomoRun?'暂停':'开始';
    }

    if(document.activeElement!==$('briRange')){ $('briRange').value=d.brightness||85; $('briTxt').textContent=(d.brightness||85)+'%'; }
    $('swNight').checked=!!d.nightMode;
    $('swOff').checked=!!d.screenOff;
    document.querySelectorAll('#knobTabs .seg-tab').forEach(b=>b.classList.toggle('active',Number(b.dataset.k)===(d.knobMode||0)));
    document.querySelectorAll('#slideTabs .seg-tab').forEach(b=>b.classList.toggle('active',Number(b.dataset.s)===(d.slideSec??10)));
    document.querySelectorAll('#transTabs .seg-tab').forEach(b=>b.classList.toggle('active',Number(b.dataset.t)===(d.trans??5)));

    $('mList').innerHTML=d.music.length?d.music.map(m=>`
      <div class="item ${d.playing&&d.track===m.name?'playing':''}">
        <span class="name"><svg class="ic ic-pri"><use href="#i-music"/></svg>${esc(m.title||m.name)} <span class="muted">(${m.kb}KB)</span></span>
        <button class="btn sec" style="padding:5px 9px;font-size:12px" onclick="qAdd('local','${esc(m.name)}','${esc(m.title||m.name)}',false)">+队列</button>
        <button class="btn sec" style="padding:5px 12px;font-size:12px" onclick="play('${m.name}')">播放</button>
        <button class="btn sec" style="padding:5px 8px" title="改歌名" onclick="renameSong('${m.name}','${esc(m.title||m.name)}')"><svg class="ic" style="width:14px;height:14px"><use href="#i-edit"/></svg></button>
        <button class="btn del" onclick="delFile('/music/${m.name}')"><svg class="ic" style="width:14px;height:14px"><use href="#i-trash"/></svg></button>
      </div>`).join(''):'<div class="muted" style="padding:12px 0">还没有上传歌曲，快传一首你们喜欢的 MP3 吧</div>';

    loadQueue();

    $('pGrid').innerHTML=d.photos.length?d.photos.map(p=>`
      <div class="pbox"><img src="/file?p=/photos/${p.name}" loading="lazy"><button onclick="delFile('/photos/${p.name}')" aria-label="删除"><svg class="ic" style="width:13px;height:13px"><use href="#i-close"/></svg></button></div>`).join(''):'<div class="muted">还没有上传照片</div>';
  }catch(e){}
}
function esc(s){return String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));}

let liveTimer=null;
function snapScreen(){
  const img=$('tvMirror');
  if(img) img.src='/api/screen.bmp?t='+Date.now();
}
function toggleLiveScreen(){
  const b=$('liveBtn');
  if(liveTimer){
    clearInterval(liveTimer); liveTimer=null;
    if(b) b.textContent='开启实时同屏';
  }else{
    snapScreen();
    liveTimer=setInterval(snapScreen, 1200);
    if(b) b.textContent='暂停实时同屏';
  }
}

async function setCh(c){ await fetch('/api/tv?ch='+c); toast('已切换到：'+CH_NAMES[c]); refresh(); setTimeout(snapScreen,500); }
async function play(f){ await fetch('/api/play?f='+encodeURIComponent(f)); toast('开始播放'); setTimeout(refresh,300); }
async function playRadio(url,name){
  toast('正在连接电台: '+name);
  await fetch(`/api/radio?url=${encodeURIComponent(url)}&name=${encodeURIComponent(name)}`);
  setTimeout(refresh,500);
}
let searchType='song', cloudLoaded=false;
function setSearchType(t,el){
  searchType=t;
  document.querySelectorAll('#sTypeTabs .seg-tab').forEach(b=>b.classList.remove('active'));
  el.classList.add('active');
  if($('radioQ').value.trim()) searchOnline();
}
function toggleCloudUp(){
  const b=$('cloudUpBox');
  const open=(b.style.display==='none');
  b.style.display=open?'block':'none';
  if(open && !$('cloudPin').value) $('cloudPin').value=localStorage.getItem('ltv_cpin')||'';
}
async function compressToMonoMp3(file, onProg){
  // 1) 解码原始音频
  const ac=new (window.AudioContext||window.webkitAudioContext)();
  const decoded=await ac.decodeAudioData(await file.arrayBuffer());
  ac.close();

  // 2) 32kHz 单声道离线声学管线：160Hz高通防破音 -> 2.6kHz人声清亮微增 -> 动态响度压缩
  const targetSR=32000;
  const targetLen=Math.ceil(decoded.duration*targetSR);
  const off=new OfflineAudioContext(1,targetLen,targetSR);
  const src=off.createBufferSource(); src.buffer=decoded;

  const hp=off.createBiquadFilter(); hp.type='highpass'; hp.frequency.value=160; hp.Q.value=0.7;
  const eq=off.createBiquadFilter(); eq.type='peaking';  eq.frequency.value=2600; eq.Q.value=1.0; eq.gain.value=2.2;
  const cmp=off.createDynamicsCompressor();
  cmp.threshold.value=-16; cmp.knee.value=18; cmp.ratio.value=4; cmp.attack.value=0.005; cmp.release.value=0.15;

  src.connect(hp); hp.connect(eq); eq.connect(cmp); cmp.connect(off.destination);
  src.start(0);
  const rendered=await off.startRendering();

  // 3) 编码为 32kHz 64kbps 单声道 MP3 (10MB -> ~1.5MB，小喇叭人声更透更响不破音)
  const ch0=rendered.getChannelData(0), len=ch0.length;
  const mono=new Int16Array(len);
  for(let i=0;i<len;i++){const v=Math.max(-1,Math.min(1,ch0[i]));mono[i]=v<0?v*32768:v*32767;}
  const enc=new lamejs.Mp3Encoder(1,targetSR,64);
  const chunks=[]; const blk=1152*40;
  for(let i=0;i<len;i+=blk){
    const buf=enc.encodeBuffer(mono.subarray(i,Math.min(len,i+blk)));
    if(buf.length) chunks.push(new Uint8Array(buf));
    if(onProg) onProg(Math.min(99,Math.round(i*100/len)));
    await new Promise(r=>setTimeout(r,0));
  }
  const end=enc.flush(); if(end.length) chunks.push(new Uint8Array(end));
  return new Blob(chunks,{type:'audio/mpeg'});
}
async function uploadCloudSongs(){
  const api=$('musicApi').value.trim().replace(/\/+$/,'');
  if(!api) return toast('请先填写并保存云端音乐 API 地址');
  const pin=($('cloudPin').value||localStorage.getItem('ltv_cpin')||'').trim();
  if(!pin) return toast('请先输入云歌单管理口令');
  const fs=$('cloudFiles').files; if(!fs.length) return toast('请先选择音频文件');
  const wantComp=$('cloudComp').checked;
  $('cloudUpBtn').disabled=true;
  for(let i=0;i<fs.length;i++){
    const f=fs[i];
    let base=f.name.replace(/\.(mp3|flac|wav|m4a|ogg)$/i,'');
    let artist='', title=base;
    if(base.includes('-')){ const p=base.split('-'); artist=p[0].trim(); title=p.slice(1).join('-').trim(); }
    let payload=f;
    const isMp3=/\.mp3$/i.test(f.name);
    if(wantComp||!isMp3){
      if(typeof lamejs==='undefined'){ if(!isMp3){ $('cloudSt').textContent='压缩库加载中，请稍等2秒重试'; $('cloudUpBtn').disabled=false; return; } }
      else{
        try{
          const origMB=(f.size/1048576).toFixed(1);
          $('cloudSt').textContent=`(${i+1}/${fs.length}) 正在压缩 ${title} (${origMB}MB)...`;
          payload=await compressToMonoMp3(f,p=>{$('cloudSt').textContent=`(${i+1}/${fs.length}) 压缩 ${title}: ${p}%`;});
          $('cloudSt').textContent=`(${i+1}/${fs.length}) 压缩完成 ${origMB}MB → ${(payload.size/1048576).toFixed(2)}MB，上传中...`;
        }catch(e){ if(!isMp3){ $('cloudSt').textContent='解码失败: '+f.name; $('cloudUpBtn').disabled=false; return; } }
      }
    }else{ $('cloudSt').textContent=`(${i+1}/${fs.length}) 正在上传 ${title}...`; }
    const r=await fetch(`${api}/api/cloud/upload?title=${encodeURIComponent(title)}&artist=${encodeURIComponent(artist)}`,{
      method:'POST', headers:{'X-Upload-Pin':pin,'Content-Type':'audio/mpeg'}, body:payload
    });
    if(!r.ok){ $('cloudSt').textContent='上传失败：口令错误或接口异常'; $('cloudUpBtn').disabled=false; return; }
  }
  $('cloudUpBtn').disabled=false; $('cloudFiles').value='';
  $('cloudSt').textContent='全部上传成功！点下方「极速播」即可零卡顿播放';
  toast('云歌单上传完成'); loadCloudList();
}
async function delCloudSong(id){
  const api=$('musicApi').value.trim().replace(/\/+$/,'');
  let pin=($('cloudPin').value||localStorage.getItem('ltv_cpin')||'').trim();
  if(!pin){ pin=(prompt('请输入云歌单管理口令：')||'').trim(); if(!pin) return; localStorage.setItem('ltv_cpin',pin); }
  if(!confirm('确定删除这首云端歌曲？')) return;
  const r=await fetch(`${api}/api/cloud?id=${encodeURIComponent(id)}`,{method:'DELETE',headers:{'X-Upload-Pin':pin}});
  if(r.ok){ toast('已从云歌单删除'); loadCloudList(); } else toast('删除失败：口令错误');
}
async function saveMusicApi(){
  const u=$('musicApi').value.trim().replace(/\/+$/,'');
  await fetch('/api/musicapi?url='+encodeURIComponent(u));
  toast('云端音乐接口已保存');
  loadCloudList();
}
let cloudItemsCache=[];
// 独立加载全部云端专属歌单，一进页面直接可见！
async function loadCloudList(){
  const api=$('musicApi').value.trim().replace(/\/+$/,'');
  if(!api){ $('cloudList').innerHTML='<div class="muted">填好上方云端音乐 API 地址后，这里会自动列出你的全部云歌单</div>'; return; }
  $('cloudList').innerHTML='<div class="muted">正在加载专属云歌单...</div>';
  try{
    const d=await (await fetch(`${api}/api/search?q=*&type=song`)).json();
    const items=(d.items||[]).filter(x=>x.type==='cloud');
    cloudItemsCache=items;
    cloudLoaded=true;
    $('cloudList').innerHTML=items.length?items.map(s=>`
      <div class="item">
        <span class="name"><svg class="ic ic-pri"><use href="#i-cloud"/></svg>${esc(s.title)} <span class="muted">· ${esc(s.artist||'')} (${s.sizeKB||0}KB)</span></span>
        <button class="btn sec" style="padding:5px 9px;font-size:12px" onclick="qAdd('cloud','${esc(s.streamUrl)}','${esc(s.title.slice(0,26))}',false)">+队列</button>
        <button class="btn" style="padding:5px 12px;font-size:12px" onclick="playCloudFast('${esc(s.streamUrl)}','${esc(s.title.slice(0,22))}')">极速播</button>
        <button class="btn del" onclick="delCloudSong('${esc(s.id)}')"><svg class="ic" style="width:14px;height:14px"><use href="#i-trash"/></svg></button>
      </div>`).join(''):'<div class="muted">云歌单还是空的，点右上角「传云歌」批量上传 MP3/FLAC 吧</div>';
  }catch(e){ $('cloudList').innerHTML='<div class="muted">加载云歌单失败，请检查接口地址</div>'; }
}

async function loadQueue(){
  try{
    const q=await (await fetch('/api/queue')).json();
    const items=q.items||[];
    if($('qCount')) $('qCount').textContent=`(${items.length})`;
    if($('qPfBadge')){
      if(q.pfReady) $('qPfBadge').textContent=`下一首已缓冲就绪: ${q.pfTitle||''}`;
      else if(q.pfBusy) $('qPfBadge').textContent=`后台预缓冲中: ${q.pfTitle||''}`;
      else $('qPfBadge').textContent=items.length?'播完自动无缝切换下一首':'支持本地+云端+电台混排';
    }
    const kindLbl={local:'本地',cloud:'云端',radio:'电台'};
    if($('qList')) $('qList').innerHTML=items.length?items.map((it,i)=>`
      <div class="item ${i===q.idx?'playing':''}">
        <span class="name" style="cursor:pointer" onclick="qAct('play',${i})">
          <span class="muted mono" style="margin-right:4px">${String(i+1).padStart(2,'0')}</span>
          <span class="muted" style="font-size:11px;padding:1px 6px;border-radius:6px;background:var(--pri-soft);color:var(--pri-vivid);margin-right:4px">${kindLbl[it.k]||'本地'}</span>
          ${esc(it.t)}
        </span>
        <button class="btn sec" style="padding:4px 9px;font-size:12px" onclick="qAct('play',${i})">播</button>
        <button class="btn del" style="padding:4px 7px" onclick="qAct('del',${i})"><svg class="ic" style="width:13px;height:13px"><use href="#i-close"/></svg></button>
      </div>`).join(''):'<div class="muted" style="padding:6px 0">队列还是空的，点下方任意歌曲旁的「+队列」即可混合排播，关掉网页也能自动连播</div>';
  }catch(e){}
}
async function qAdd(k,r,t,playNow){
  const url=`/api/queue/add?k=${encodeURIComponent(k)}&r=${encodeURIComponent(r)}&t=${encodeURIComponent(t)}&play=${playNow?1:0}`;
  const resp=await fetch(url,{method:'POST'});
  if(!resp.ok) return toast('队列已满（最多 30 首）');
  toast(`已加入队列：${t}`);
  loadQueue();
  if(playNow) setTimeout(refresh,400);
}
async function qAct(a,i=0){
  await fetch(`/api/queue/act?a=${a}&i=${i}`);
  if(a==='clear') toast('已清空播放队列');
  loadQueue();
  if(a==='play') setTimeout(refresh,400);
}
async function qAddAllCloud(){
  if(!cloudItemsCache.length) return toast('云歌单为空，请先点击刷新');
  const body=cloudItemsCache.slice(0,30).map(s=>`cloud\t${s.streamUrl}\t${(s.title||'云端歌曲').slice(0,26)}`).join('\n');
  const r=await fetch('/api/queue/batch?play=1',{method:'POST',body});
  toast(`已批量加入 ${await r.text()} 首云端歌曲`);
  loadQueue(); setTimeout(refresh,500);
}
async function qAddAllLocal(){
  const ms=(lastState.music||[]);
  if(!ms.length) return toast('本地还没有歌曲');
  const body=ms.slice(0,30).map(m=>`local\t${m.name}\t${m.title||m.name}`).join('\n');
  const r=await fetch('/api/queue/batch?play=1',{method:'POST',body});
  toast(`已批量加入 ${await r.text()} 首本地歌曲`);
  loadQueue(); setTimeout(refresh,500);
}
function qAddCustomUrl(){
  const u=$('radioUrl').value.trim();
  if(!u.startsWith('http')) return toast('请输入以 http:// 或 https:// 开头的链接');
  const isMp3=u.toLowerCase().includes('.mp3');
  qAdd(isMp3?'cloud':'radio',u,isMp3?'自定义云端音频':'自定义网络电台',false);
}
// 极速零卡顿播放：浏览器先吃代理 1 秒拉下整首 MP3 → 局域网 1.5 秒秒推到小电视 8MB PSRAM 内存离线播！
async function playCloudFast(url,name){
  $('cloudSt').textContent=`浏览器极速缓冲「${name}」...`;
  try{
    const resp=await fetch(url);
    if(!resp.ok) throw 0;
    const blob=await resp.blob();
    if(blob.size>6*1024*1024) throw 0; // 超过 6MB 自动走直连流
    $('cloudSt').textContent=`已拉取 ${(blob.size/1048576).toFixed(2)}MB，正在推送至小电视 8MB 内存...`;
    const fd=new FormData(); fd.append('file',blob,'cloud.mp3');
    const r=await fetch(`/api/playmem?title=${encodeURIComponent(name)}&size=${blob.size}`,{method:'POST',body:fd});
    if(r.ok){
      $('cloudSt').textContent=`「${name}」已载入小电视内存，零卡顿播放中`;
      toast('已载入内存零卡顿播放');
      setTimeout(refresh,400);
      return;
    }
  }catch(e){}
  $('cloudSt').textContent='已切换小电视直连云端流播放...';
  playRadio(url,name);
}
function playCustomRadio(){
  const u=$('radioUrl').value.trim();
  if(!u.startsWith('http')) return toast('请输入以 http:// 或 https:// 开头的电台/MP3 链接');
  playRadio(u,'自定义网络电台');
}
async function searchOnline(preset){
  const q=(preset||$('radioQ').value).trim(); if(!q) return toast('请输入搜索关键词');
  $('radioQ').value=q;
  const api=$('musicApi').value.trim().replace(/\/+$/,'');
  $('radioRes').innerHTML='<div class="muted" style="padding:6px 0">正在云端搜索...</div>';
  try{
    let items=[];
    if(api){
      const d=await (await fetch(`${api}/api/search?q=${encodeURIComponent(q)}&type=${searchType}`)).json();
      items=(d.items||[]);
    }else{
      const url=`https://de1.api.radio-browser.info/json/stations/search?name=${encodeURIComponent(q)}&codec=MP3&bitrateMax=128&limit=25&order=clickcount&reverse=true&hidebroken=true`;
      const list=await (await fetch(url)).json();
      items=list.filter(s=>{
        const u=(s.url_resolved||'').toLowerCase();
        return u.startsWith('http://') && !u.endsWith('.m3u') && !u.endsWith('.m3u8') && !u.endsWith('.pls');
      }).slice(0,12).map(s=>({title:s.name,artist:(s.bitrate||128)+'k FM',type:'radio',streamUrl:s.url_resolved}));
    }
    $('radioRes').innerHTML=items.length?items.map(s=>`
      <div class="item">
        <span class="name"><svg class="ic ic-pri"><use href="#i-music"/></svg>${esc(s.title)} <span class="muted">· ${esc(s.artist||'')}</span></span>
        <button class="btn sec" style="padding:5px 9px;font-size:12px" onclick="qAdd('${s.type==='radio'?'radio':'cloud'}','${esc(s.streamUrl)}','${esc(s.title.slice(0,26))}',false)">+队列</button>
        <button class="btn sec" style="padding:5px 12px;font-size:12px" onclick="${s.type==='radio'?'playRadio':'playCloudFast'}('${esc(s.streamUrl)}','${esc(s.title.slice(0,22))}')">播放</button>
      </div>`).join(''):'<div class="muted" style="padding:6px 0">没找到结果，换个关键词或切换「搜歌曲 / 搜电台」试试</div>';
  }catch(e){ $('radioRes').innerHTML='<div class="muted" style="padding:6px 0">搜索接口连接失败，请检查云端音乐 API 地址</div>'; }
}
async function ctrl(a){ await fetch('/api/ctrl?a='+a); setTimeout(refresh,250); }
async function setVol(v){ await fetch('/api/vol?v='+v); $('mVol').textContent=v+'%'; }
async function setPlayMode(m){ await fetch('/api/mode?m='+m); toast('已切换播放模式'); refresh(); }
async function setEq(m){ await fetch('/api/eq?m='+m); toast('音效已切换：'+['原声','暖音人声','复古电台','饱满低音'][m]); refresh(); setTimeout(snapScreen,350); }
async function setLamp(m){ await fetch('/api/lamp?m='+m); toast('夜灯：'+['已关闭','暖黄夜灯','樱花粉氛围','亮白手电'][m]); refresh(); }
async function pomoAct(a){ await fetch('/api/pomo?a='+a); refresh(); setTimeout(snapScreen,260); }
async function pomoSetCustom(brk){
  const m=Math.max(1,Math.min(90,parseInt($('pomoCustom').value,10)||25));
  $('pomoCustom').value=m;
  await fetch(`/api/pomo?a=set&m=${m}&b=${brk}`);
  toast(`已设为${brk?'休息':'专注'} ${m} 分钟`);
  refresh(); setTimeout(snapScreen,260);
}
async function toggleSleep(){
  const next=lastState.screenOff?0:1;
  await fetch(`/api/display?off=${next}`);
  toast(next?'已息屏休眠':'已点亮屏幕');
  refresh();
}
async function saveDisplay(){
  const bri=$('briRange').value, n=$('swNight').checked?1:0, off=$('swOff').checked?1:0;
  await fetch(`/api/display?bri=${bri}&night=${n}&off=${off}`);
  toast('屏幕设置已生效');
}
async function setKnobMode(k){
  await fetch(`/api/display?knob=${k}`);
  toast('旋钮模式已切换'); refresh();
}
async function setTrans(n){
  await fetch(`/api/display?trans=${n}`);
  document.querySelectorAll('#transTabs .seg-tab').forEach(b=>b.classList.toggle('active',Number(b.dataset.t)===n));
  if(n!==6){ await fetch('/api/tv?ch='+(lastState.channel||0)); }
  toast('换台特效已切换'); refresh();
}
async function setSlide(s){
  await fetch(`/api/display?slide=${s}`);
  toast(s===0?'已定格当前照片':'轮播间隔已设为 '+s+' 秒'); refresh();
}
async function renameSong(fname,oldTitle){
  const t=prompt('输入新的歌曲显示名称：',oldTitle);
  if(!t||!t.trim()) return;
  await fetch(`/api/rename?f=${encodeURIComponent(fname)}&t=${encodeURIComponent(t.trim())}`);
  toast('歌名已更新'); refresh();
}
async function reinitScreen(){
  await fetch('/api/display?reinit=1');
  toast('已重新初始化屏幕');
}
async function saveWeather(){
  const [city,lat,lon]=$('wCitySel').value.split('|');
  toast('正在同步天气...');
  await fetch(`/api/weather?city=${encodeURIComponent(city)}&lat=${lat}&lon=${lon}`);
  toast('天气同步完成');
  refresh();
}
async function saveLove(){
  await fetch(`/api/love?d=${encodeURIComponent($('lDate').value)}&n=${encodeURIComponent($('lNote').value)}`);
  toast('纪念日与情话已保存'); refresh();
}
async function delFile(p){
  if(!confirm('确定删除这个文件吗？')) return;
  await fetch('/api/del?p='+encodeURIComponent(p));
  toast('已删除'); refresh();
}

async function upMusic(){
  const fs=$('mFile').files; if(!fs.length) return;
  const bar=$('mProg'), fill=bar.firstElementChild;
  bar.style.display='block'; fill.style.width='5%';
  for(let i=0;i<fs.length;i++){
    const f=fs[i];
    const title=f.name.replace(/\.(mp3|wav|flac|m4a|ogg)$/i,'');
    let payload=f, ext='.mp3';
    const isMp3=/\.mp3$/i.test(f.name);
    if((!isMp3 || f.size>2*1024*1024) && typeof lamejs!=='undefined'){
      try{
        const origMB=(f.size/1048576).toFixed(1);
        $('mSt').textContent=`(${i+1}/${fs.length}) 正在压缩 ${title} (${origMB}MB)...`;
        payload=await compressToMonoMp3(f,p=>{ fill.style.width=Math.round(p*0.7)+'%'; $('mSt').textContent=`(${i+1}/${fs.length}) 压缩 ${title}: ${p}%`; });
        $('mSt').textContent=`(${i+1}/${fs.length}) ${origMB}MB → ${(payload.size/1048576).toFixed(2)}MB，写入本地...`;
      }catch(e){ if(!isMp3){ $('mSt').textContent='解码失败: '+f.name; continue; } }
    }else{
      if(/\.wav$/i.test(f.name)) ext='.wav';
      $('mSt').textContent=`(${i+1}/${fs.length}) 上传中 ${title}...`;
    }
    const freeBytes=Math.max(0,(Number(lastState.totalMB||9.76)-Number(lastState.usedMB||0))*1048576);
    if(payload.size>freeBytes-128*1024){
      $('mSt').textContent=`本地闪存剩余不足（剩 ${(freeBytes/1048576).toFixed(1)}MB），请点上方「我的专属云歌单 → 传云歌」存云端！`;
      break;
    }
    fill.style.width='85%';
    const safe='song_'+Date.now().toString(36)+ext;
    const fd=new FormData(); fd.append('file',payload,safe);
    const r=await fetch(`/api/upload?dir=/music&title=${encodeURIComponent(title)}`,{method:'POST',body:fd});
    if(r.ok){ fill.style.width='100%'; await refresh(); }
    else { $('mSt').textContent='上传失败: '+title; break; }
  }
  $('mFile').value='';
  setTimeout(()=>{ bar.style.display='none'; fill.style.width='0%'; },1200);
  if(!$('mSt').textContent.includes('不足') && !$('mSt').textContent.includes('失败')){
    $('mSt').textContent='全部优化并上传完成'; toast('本地歌曲上传完成');
  }
}

function imgTo320(file){
  return new Promise((res,rej)=>{
    const im=new Image();
    im.onload=()=>{
      const c=document.createElement('canvas'); c.width=320; c.height=240;
      const g=c.getContext('2d');
      const s=Math.max(320/im.width,240/im.height);
      g.drawImage(im,(320-im.width*s)/2,(240-im.height*s)/2,im.width*s,im.height*s);
      c.toBlob(b=>b?res(b):rej(),'image/jpeg',0.86);
    };
    im.onerror=rej; im.src=URL.createObjectURL(file);
  });
}
async function upPhotos(){
  const fs=$('pFile').files; if(!fs.length) return;
  for(let i=0;i<fs.length;i++){
    $('pSt').textContent=`处理并上传 ${i+1}/${fs.length}...`;
    const blob=await imgTo320(fs[i]);
    const fd=new FormData(); fd.append('file',blob,`pic_${Date.now()}_${i}.jpg`);
    await fetch('/api/upload?dir=/photos',{method:'POST',body:fd});
  }
  $('pFile').value='';
  $('pSt').textContent='全部上传完成'; toast('照片已同步到小电视'); refresh();
}

function setTpl(i,el){
  curTpl=i;
  document.querySelectorAll('#tplTabs .seg-tab').forEach(b=>b.classList.remove('active'));
  el.classList.add('active'); drawCard();
}
function loadCardImg(inp){
  const f=inp.files[0]; if(!f) return;
  const im=new Image(); im.onload=()=>{ cardImg=im; drawCard(); }; im.src=URL.createObjectURL(f);
}
function drawCard(){
  const c=$('cardCanvas'), g=c.getContext('2d');
  const title=$('cTitle').value||'', sub=$('cSub').value||'';
  g.clearRect(0,0,320,240);
  if(curTpl===0){
    const gr=g.createLinearGradient(0,0,320,240);
    gr.addColorStop(0,'#FFE4EE'); gr.addColorStop(1,'#E0F4F8');
    g.fillStyle=gr; g.fillRect(0,0,320,240);
    g.fillStyle='rgba(255,255,255,0.82)'; g.fillRect(20,20,280,200);
    g.fillStyle='#FF7FA8'; g.fillRect(20,20,280,6);
    g.fillStyle='#F33A7B'; g.font='bold 24px "PingFang SC","Microsoft YaHei",sans-serif'; g.textAlign='center';
    g.fillText(title,160,104,260);
    g.fillStyle='#4A4A52'; g.font='15px "PingFang SC","Microsoft YaHei",sans-serif';
    g.fillText(sub,160,144,256);
    g.fillStyle='#A1A1AA'; g.font='12px monospace';
    g.fillText('LOVE MINI TV · '+new Date().toISOString().slice(0,10),160,196);
  }else if(curTpl===1){
    g.fillStyle='#FAF5EC'; g.fillRect(0,0,320,240);
    g.fillStyle='#1E1E22'; g.fillRect(16,14,288,164);
    if(cardImg){
      const s=Math.max(288/cardImg.width,164/cardImg.height);
      g.save(); g.beginPath(); g.rect(16,14,288,164); g.clip();
      g.drawImage(cardImg,16+(288-cardImg.width*s)/2,14+(164-cardImg.height*s)/2,cardImg.width*s,cardImg.height*s);
      g.restore();
    }else{
      g.fillStyle='#FF7FA8'; g.font='bold 18px "PingFang SC",sans-serif'; g.textAlign='center';
      g.fillText('可选配一张合照背景',160,102);
    }
    g.fillStyle='#2B2724'; g.font='bold 16px "PingFang SC","Microsoft YaHei",sans-serif'; g.textAlign='center';
    g.fillText(title+'  '+sub,160,210,290);
  }else if(curTpl===2){
    const gr=g.createLinearGradient(0,0,320,240);
    gr.addColorStop(0,'#141526'); gr.addColorStop(1,'#2A1B3D');
    g.fillStyle=gr; g.fillRect(0,0,320,240);
    g.strokeStyle='#FF7FA8'; g.lineWidth=2; g.strokeRect(16,16,288,208);
    g.fillStyle='#FFD040'; g.font='bold 24px "PingFang SC","Microsoft YaHei",sans-serif'; g.textAlign='center';
    g.fillText(title,160,104,260);
    g.fillStyle='#E4E4E7'; g.font='15px "PingFang SC","Microsoft YaHei",sans-serif';
    g.fillText(sub,160,144,256);
    g.fillStyle='#86C3D0'; g.font='12px monospace';
    g.fillText('ON AIR · LATE NIGHT RADIO',160,196);
  }else{
    g.fillStyle='#F5EFE6'; g.fillRect(0,0,320,240);
    g.fillStyle='#D86828'; g.fillRect(24,24,6,192);
    g.fillStyle='#262422'; g.font='bold 24px "PingFang SC","Microsoft YaHei",sans-serif'; g.textAlign='left';
    g.fillText(title,46,96,250);
    g.fillStyle='#57534E'; g.font='15px "PingFang SC","Microsoft YaHei",sans-serif';
    g.fillText(sub,46,138,250);
    g.fillStyle='#D86828'; g.font='bold 12px monospace';
    g.fillText('NOTE · '+new Date().toISOString().slice(0,10),46,196);
  }
}
async function sendCard(){
  $('cSendBtn').disabled=true; drawCard();
  $('cardCanvas').toBlob(async b=>{
    const fd=new FormData(); fd.append('file',b,`card_${Date.now()}.jpg`);
    const r=await fetch('/api/upload?dir=/photos',{method:'POST',body:fd});
    $('cSendBtn').disabled=false;
    if(r.ok){ await fetch('/api/tv?ch=0'); toast('情话卡片已推送到小电视'); refresh(); }
    else toast('推送失败');
  },'image/jpeg',0.9);
}

function openWifiDrop(){ $('wDrop').classList.add('open'); if(!wifiScanned) scanWifi(false); }
document.addEventListener('click',e=>{ if(!e.target.closest('.combo')) $('wDrop').classList.remove('open'); });
async function scanWifi(force){
  $('wDropTip').textContent='正在扫描 2.4G Wi-Fi...';
  try{
    wifiNets=await (await fetch('/api/wifi/scan')).json(); wifiScanned=true;
    $('wDropTip').textContent=`发现 ${wifiNets.length} 个网络`; filterWifi();
  }catch(e){ $('wDropTip').textContent='扫描失败，可直接手动输入'; }
}
function filterWifi(){
  const q=$('wSsid').value.trim().toLowerCase();
  const list=q?wifiNets.filter(n=>n.ssid.toLowerCase().includes(q)):wifiNets;
  $('wList').innerHTML=list.map(n=>`<div class="drop-item" onclick="$('wSsid').value='${esc(n.ssid)}';$('wDrop').classList.remove('open')"><span class="row" style="gap:6px"><svg class="ic" style="width:14px;height:14px"><use href="#${n.lock?'i-lock':'i-unlock'}"/></svg>${esc(n.ssid)}</span><span class="muted mono">${n.rssi}dBm</span></div>`).join('');
}
async function saveWifi(){
  const s=$('wSsid').value.trim(); if(!s) return toast('请先选择或输入 Wi-Fi');
  await fetch(`/api/wifi?s=${encodeURIComponent(s)}&p=${encodeURIComponent($('wPass').value)}`);
  toast('已保存 Wi-Fi，小电视重启联网中...');
}

async function checkCloudOta(){
  const u=$('otaUrl').value.trim();
  if(!u){ toast('请先填写云端 OTA 地址'); return; }
  $('chkBtn').disabled=true; $('goCloudBtn').style.display='none'; $('oSt').textContent='正在检查云端版本...';
  const cur=lastState.ver||$('sVer').textContent;
  try{
    const r=await fetch(u+(u.includes('?')?'&':'?')+'t='+Date.now());
    if(!r.ok) throw 0;
    const d=await r.json();
    $('chkBtn').disabled=false;
    if(d.version && d.version!==cur && d.url){
      cloudBinUrl=d.url;
      $('oSt').textContent=`发现新版本 ${d.version}（当前 ${cur}）${d.notes?' · '+d.notes:''}`;
      $('goCloudBtn').style.display='inline-flex';
    }else{
      $('oSt').textContent=`已是最新版本 ${cur}`;
    }
    return;
  }catch(e){}
  try{
    const d=await (await fetch('/api/ota/check?url='+encodeURIComponent(u))).json();
    $('chkBtn').disabled=false;
    if(!d.ok){ $('oSt').textContent='检查失败：'+(d.err||'未知错误'); return; }
    if(d.hasUpdate){
      cloudBinUrl=d.binUrl;
      $('oSt').textContent=`发现新版本 ${d.remote}（当前 ${d.current}）${d.notes?' · '+d.notes:''}`;
      $('goCloudBtn').style.display='inline-flex';
    }else{
      $('oSt').textContent=`已是最新版本 ${d.current}`;
    }
  }catch(e){ $('chkBtn').disabled=false; $('oSt').textContent='请求失败'; }
}
function waitReboot(msg){
  let n=0; $('oSt').textContent=msg;
  const t=setInterval(async()=>{
    n++; $('oSt').textContent=`${msg} (${n*2}s)...`;
    try{ const r=await fetch('/api/status',{cache:'no-store'}); if(r.ok){ clearInterval(t); $('oSt').textContent='升级成功！刷新中...'; setTimeout(()=>location.reload(),800); } }catch(e){}
    if(n>90){ clearInterval(t); $('oSt').textContent='等待时间较长，请查看小电视屏幕进度或手动刷新网页'; }
  },2000);
}
async function startCloudOta(){
  if(!cloudBinUrl) return;
  $('goCloudBtn').disabled=true;
  try{
    $('oSt').textContent='极速通道：浏览器正在从云端拉取固件...';
    const resp=await fetch(cloudBinUrl+(cloudBinUrl.includes('?')?'&':'?')+'t='+Date.now());
    if(!resp.ok) throw 0;
    const total=Number(resp.headers.get('content-length')||0);
    const reader=resp.body.getReader();
    const chunks=[]; let got=0;
    while(true){
      const {done,value}=await reader.read();
      if(done) break;
      chunks.push(value); got+=value.length;
      if(total>0) $('oSt').textContent=`极速下载固件 ${Math.round(got/total*100)}% (${Math.round(got/1024)}KB)...`;
    }
    const blob=new Blob(chunks,{type:'application/octet-stream'});
    $('oSt').textContent='下载完成，正在局域网秒推给小电视...';
    const xhr=new XMLHttpRequest();
    xhr.open('POST','/api/ota',true);
    xhr.upload.onprogress=e=>{ if(e.lengthComputable) $('oSt').textContent=`局域网刷写中 ${Math.round(e.loaded/e.total*100)}%...`; };
    xhr.onload=()=>{ if(xhr.status===200) waitReboot('刷写完成，小电视重启中'); else { $('goCloudBtn').disabled=false; $('oSt').textContent='刷写失败'; } };
    xhr.onerror=()=>waitReboot('刷写完成，小电视重启中');
    const fd=new FormData(); fd.append('update',blob,'firmware.bin'); xhr.send(fd);
    return;
  }catch(e){}
  $('oSt').textContent='正在由小电视直连云端拉取固件...';
  await fetch('/api/ota/cloud?url='+encodeURIComponent(cloudBinUrl),{method:'POST'});
  waitReboot('小电视正在拉取云端固件并重启');
}
function upOta(){
  const f=$('oFile').files[0]; if(!f) return toast('请先选择 .bin 固件');
  $('oUpBtn').disabled=true;
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/api/ota',true);
  xhr.upload.onprogress=e=>{ if(e.lengthComputable) $('oSt').textContent=`上传固件 ${Math.round(e.loaded/e.total*100)}%...`; };
  xhr.onload=()=>{ if(xhr.status===200) waitReboot('刷写完成，等待重启'); else { $('oUpBtn').disabled=false; $('oSt').textContent='升级失败'; } };
  xhr.onerror=()=>waitReboot('刷写完成，等待重启');
  const fd=new FormData(); fd.append('update',f,f.name); xhr.send(fd);
}

let todos=[];
async function loadTodos(){
  try{
    const r=await fetch('/api/todos');
    if(r.ok){ const arr=await r.json(); if(Array.isArray(arr)) todos=arr; }
  }catch(e){}
  renderTodoUI();
}
function renderTodoUI(){
  const done=todos.filter(t=>t.d).length;
  const st=$('todoStat'); if(st) st.textContent=`${done} / ${todos.length} 已完成`;
  const box=$('todoList'); if(!box) return;
  box.innerHTML=todos.length?todos.map((t,i)=>`
    <div class="row" style="justify-content:space-between;background:var(--sub-bg);padding:8px 10px;border-radius:10px;border:1px solid var(--border)">
      <label class="row" style="gap:8px;cursor:pointer;flex:1;min-width:0">
        <input type="checkbox" ${t.d?'checked':''} onchange="toggleTodo(${i})" style="width:16px;height:16px;accent-color:var(--pri)">
        <span style="overflow:hidden;text-overflow:ellipsis;white-space:nowrap;${t.d?'text-decoration:line-through;opacity:.55':''}">${esc(t.t)}</span>
      </label>
      <button class="btn sec" style="padding:3px 8px;font-size:12px" onclick="delTodo(${i})">删除</button>
    </div>`).join(''):'<div class="muted" style="font-size:12px">还没有待办，添一条自动同步到小电视 CH 05 吧</div>';
}
async function syncTodosToTv(){
  await fetch('/api/todos',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(todos)});
  const cv=$('todoCanvas'), ctx=cv.getContext('2d');
  // 樱花咖啡馆手账风 320x240 高清中文卡片
  ctx.fillStyle='#FBF4EE'; ctx.fillRect(0,0,320,240);
  const rr=(x,y,w,h,r)=>{ctx.beginPath();ctx.roundRect(x,y,w,h,r);};
  ctx.fillStyle='#FFF9F5'; ctx.strokeStyle='#F3CCD6'; ctx.lineWidth=2;
  rr(10,10,300,220,16); ctx.fill(); ctx.stroke();
  // 顶部粉白条纹咖啡馆标题栏
  ctx.fillStyle='#FF7FA8'; rr(11,11,298,42,14); ctx.fill();
  ctx.fillRect(11,32,298,21);
  ctx.fillStyle='#FFFFFF'; ctx.font='bold 17px "Microsoft YaHei","PingFang SC",sans-serif';
  ctx.fillText('CAFE TO-DO · 待办手账', 24, 38);
  const done=todos.filter(t=>t.d).length, total=todos.length;
  ctx.fillStyle='#FFD9E4'; rr(238,20,60,22,11); ctx.fill();
  ctx.fillStyle='#F33A7B'; ctx.font='bold 13px monospace'; ctx.textAlign='center';
  ctx.fillText(`${done}/${total}`, 268, 35); ctx.textAlign='left';
  // 进度条
  ctx.fillStyle='#EBD9D2'; rr(22,60,276,6,3); ctx.fill();
  if(total>0 && done>0){ ctx.fillStyle='#FF7FA8'; rr(22,60,Math.max(8,276*done/total),6,3); ctx.fill(); }
  // 最多展示 5 条待办 (优先未完成)
  const list=[...todos.filter(t=>!t.d), ...todos.filter(t=>t.d)].slice(0,5);
  if(!list.length){
    ctx.fillStyle='#9A6B55'; ctx.font='15px "Microsoft YaHei",sans-serif'; ctx.textAlign='center';
    ctx.fillText('今天暂时没有待办，轻松一下吧 ~', 160, 145); ctx.textAlign='left';
  }else{
    list.forEach((it,idx)=>{
      const y=74+idx*30;
      ctx.fillStyle=it.d?'#FBF4EE':'#FCE8EE'; ctx.strokeStyle='#F3CCD6'; ctx.lineWidth=1;
      rr(20,y,280,25,8); ctx.fill(); ctx.stroke();
      ctx.fillStyle=it.d?'#F33A7B':'#FFFFFF'; ctx.strokeStyle='#FF7FA8'; ctx.lineWidth=1.5;
      rr(28,y+5,15,15,4); ctx.fill(); ctx.stroke();
      if(it.d){
        ctx.strokeStyle='#FFFFFF'; ctx.lineWidth=2;
        ctx.beginPath(); ctx.moveTo(31,y+12); ctx.lineTo(34,y+16); ctx.lineTo(40,y+9); ctx.stroke();
      }
      ctx.fillStyle=it.d?'#A58F86':'#5A3A2E';
      ctx.font=(it.d?'13px':'bold 14px')+' "Microsoft YaHei","PingFang SC",sans-serif';
      const txt=it.t.length>16?it.t.slice(0,16)+'…':it.t;
      ctx.fillText(txt, 50, y+17);
      if(it.d){
        const tw=ctx.measureText(txt).width;
        ctx.strokeStyle='#A58F86'; ctx.lineWidth=1.2;
        ctx.beginPath(); ctx.moveTo(50,y+13); ctx.lineTo(50+tw,y+13); ctx.stroke();
      }
    });
  }
  const blob=await new Promise(res=>cv.toBlob(res,'image/jpeg',0.88));
  const fd=new FormData(); fd.append('file',blob,'todo_card.jpg');
  await fetch('/api/upload?dir=/todo',{method:'POST',body:fd});
  setTimeout(snapScreen,450);
}
async function addTodo(){
  const inp=$('todoIn'), v=(inp.value||'').trim();
  if(!v) return;
  todos.unshift({t:v,d:false});
  inp.value='';
  renderTodoUI();
  await syncTodosToTv();
  toast('已添加并同步到小电视 CH 05');
}
async function toggleTodo(i){
  if(!todos[i]) return;
  todos[i].d=!todos[i].d;
  renderTodoUI();
  await syncTodosToTv();
}
async function delTodo(i){
  todos.splice(i,1);
  renderTodoUI();
  await syncTodosToTv();
  toast('已删除待办');
}

drawCard(); loadTodos(); refresh(); setInterval(refresh,4000);
</script>
</body>
</html>
)rawliteral";
