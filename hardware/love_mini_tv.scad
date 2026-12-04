// ============================================================================
// 送对象的「复古迷你小电视 · 照片 & 情话相框」(Parametric OpenSCAD)
// 适配硬件：你手头现成的 ESP32-S3-N16R8 + 2.4寸 TFT (带 EC11 旋钮一体板) + 可选小喇叭
// 玩法：
//   - 拧右侧旋钮：翻看你们的彩色合影 / 情话卡片 / 纪念日倒计时
//   - 按下旋钮：播放背景音乐或语音告白 / 切换时钟天气模式
//   - 手机连 Wi-Fi 打开网页：随时上传新照片、修改文字，不用重新刷代码！
// ============================================================================

// ==================== 1. 渲染模式与配色预览 ====================
show_which = "assembled"; // [assembled, tv_body, back_cover, antenna_ears]

// 3 套高颜值礼物配色预览 (右侧“定制”面板下拉框一键切换):
//   cream - 【推荐】奶油复古白 + 焦糖棕框 + 暖金旋钮 (百搭耐看)
//   pink  - 草莓牛奶粉 + 奶油白框 + 玫瑰金旋钮 (少女心爆棚)
//   mint  - 复古薄荷绿 + 奶白框 + 暖橙旋钮 (日系桌搭神机)
color_theme = "cream"; // [cream, pink, mint]

show_antennas = true;         // 顶部可爱复古兔耳小天线开关
show_screen_preview = true;   // 是否在预览中显示屏幕画面与旋钮
explode_gap = 0; // [0:1:30]
$fn = 64;


// ==================== 2. 迷你小电视尺寸参数 (94 x 64 x 46 mm，手掌大小超精致) ====================
tv_w = 94.0;            // 电视总宽 X (mm)
tv_h = 64.0;            // 电视总高 Z (mm)
tv_d = 46.0;            // 电视总深 Y (mm，足够轻松装进你的 N16R8 + 杜邦线 + 可选小喇叭)
wall_t = 2.4;
corner_r = 9.0;         // 圆润胖嘟嘟复古圆角

// --- 2.4 寸 TFT + EC11 一体屏参数 (到货后用卡尺微调即可) ---
scr_win_w = 50.0;       // 2.4 寸可视屏宽 (mm)
scr_win_h = 37.5;       // 2.4 寸可视屏高 (mm)
scr_x = -12.5;          // 屏幕中心 X (偏左，右侧留给旋钮和喇叭格栅)
scr_z = 0.0;            // 屏幕中心 Z (相对机身中线)

knob_x = 28.5;          // 旋钮中心 X (mm)
knob_z = 11.5;          // 旋钮中心 Z (mm，位于屏幕右上侧)
knob_hole_d = 8.0;      // 旋钮轴孔径 (mm)

// --- 底部 4 条小胖腿 ---
leg_h = 6.5;            // 电视小短腿高度 (mm)
leg_d_top = 8.0;
leg_d_bot = 5.5;


// ==================== 3. 配色方案 ====================
eps = 0.02;
function c_body()  = (color_theme == "pink") ? "#f4c6ce" : (color_theme == "mint" ? "#b8dfd0" : "#f2ece1");
function c_bezel() = (color_theme == "pink") ? "#faf6f0" : (color_theme == "mint" ? "#f6f2e8" : "#c97b4b");
function c_knob()  = (color_theme == "pink") ? "#e8a598" : (color_theme == "mint" ? "#f06a38" : "#d9a760");
function c_leg()   = (color_theme == "pink") ? "#d48a98" : (color_theme == "mint" ? "#6b9687" : "#8c5a3c");


// ==================== 4. 基础几何模块 ====================
// XZ 平面圆角长方体 (正面朝 -Y，背面朝 +Y)
module tv_box(w, d, h, r) {
    r_s = min(r, w / 2 - 0.1, h / 2 - 0.1);
    rotate([-90, 0, 0])
        hull() {
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * (w / 2 - r_s), sy * (h / 2 - r_s), 0])
                    cylinder(r = r_s, h = d);
            }
        }
}

// 前后带 45° 圆润倒角的电视外壳
module tv_chamfered(w, d, h, r, ch = 2.0) {
    hull() {
        tv_box(w - 2 * ch, 0.02, h - 2 * ch, max(1.0, r - ch));
        translate([0, ch, 0]) tv_box(w, 0.02, h, r);
        translate([0, d - ch, 0]) tv_box(w, 0.02, h, r);
        translate([0, d - 0.02, 0]) tv_box(w - 2 * ch, 0.02, h - 2 * ch, max(1.0, r - ch));
    }
}


// ==================== 5. 核心打印件 Module ====================

// 组件 1：小电视主机身 (前面板朝下平放，0 支撑打印)
module tv_body() {
    difference() {
        union() {
            // 1) 圆润复古小电视主体 (后侧留 3 mm 给后盖)
            tv_chamfered(tv_w, tv_d - 3.0, tv_h, corner_r, ch = 2.2);

            // 2) 底部 4 条复古外八字小短腿
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * (tv_w / 2 - 14.0), tv_d / 2 + sy * (tv_d / 2 - 11.0), -tv_h / 2 + 1.5])
                    rotate([sy * 8, -sx * 10, 0])
                        translate([0, 0, -leg_h])
                            cylinder(d1 = leg_d_bot, d2 = leg_d_top, h = leg_h + 2.0);
            }
        }

        // 挖空内部大空间 (轻松装进你的 N16R8 + 杜邦线 + 喇叭)
        translate([0, 3.2, 0])
            tv_box(tv_w - 2 * wall_t, tv_d, tv_h - 2 * wall_t, max(1.0, corner_r - wall_t));

        // 左侧 2.4 寸 CRT 屏幕内凹视窗 (带大倒角更有老电视深邃感)
        translate([scr_x, -eps, scr_z])
            tv_box(scr_win_w, 5.0, scr_win_h, 3.5);
        hull() {
            translate([scr_x, -eps, scr_z])
                tv_box(scr_win_w + 3.6, 0.02, scr_win_h + 3.6, 5.0);
            translate([scr_x, 2.2, scr_z])
                tv_box(scr_win_w, 0.02, scr_win_h, 3.5);
        }

        // 右上角 EC11 旋钮过孔
        translate([knob_x, -eps, knob_z])
            rotate([-90, 0, 0])
                cylinder(d = knob_hole_d, h = 6.0);

        // 右下角复古横条喇叭声栅 (5 条精致细槽，装不装喇叭都超有复古味！)
        for (i = [0 : 4]) {
            sz = -5.5 - i * 3.4;
            translate([knob_x, -eps, sz])
                rotate([-90, 0, 0])
                    hull() {
                        translate([-7.5, 0, 0]) cylinder(d = 1.6, h = 5.0);
                        translate([ 7.5, 0, 0]) cylinder(d = 1.6, h = 5.0);
                    }
        }

        // 顶部兔耳天线插孔 (可拔插)
        if (show_antennas) {
            translate([0, 14.0, tv_h / 2 - 2.0])
                cylinder(d = 6.4, h = 4.0);
        }
    }
}

// 组件 2：小电视装饰前框 (可单独打印撞色贴在电视正面，或直接双色打印)
module front_bezel_frame() {
    difference() {
        translate([scr_x, -0.8, scr_z])
            tv_box(scr_win_w + 7.5, 1.2, scr_win_h + 7.5, 6.2);
        translate([scr_x, -1.5, scr_z])
            tv_box(scr_win_w + 1.0, 3.0, scr_win_h + 1.0, 4.0);
    }
}

// 组件 3：后盖 (带居中 Type-C 供电口 + 散热孔，平放 0 支撑)
module back_cover() {
    difference() {
        union() {
            tv_chamfered(tv_w, 3.2, tv_h, corner_r, ch = 1.2);
            // 向前伸入的止口定位边
            translate([0, -2.2, 0])
                difference() {
                    tv_box(tv_w - 2 * wall_t - 0.5, 2.4, tv_h - 2 * wall_t - 0.5, max(1.0, corner_r - wall_t - 0.25));
                    translate([0, -0.5, 0])
                        tv_box(tv_w - 2 * wall_t - 3.0, 3.5, tv_h - 2 * wall_t - 3.0, max(1.0, corner_r - wall_t - 1.5));
                }
        }
        // 下方居中 Type-C 供电口
        translate([0, -2.0, -tv_h / 2 + 10.0])
            tv_box(11.0, 8.0, 5.5, 2.0);
        // 背面 3 条极简散热槽
        for (i = [-1, 0, 1]) {
            translate([0, -2.0, 10.0 + i * 5.0])
                tv_box(36.0, 8.0, 2.0, 0.9);
        }
    }
}

// 组件 4：顶部可爱兔耳小天线 (单独打印插入顶部圆孔)
module antenna_ears() {
    // 底座小半圆帽
    cylinder(d = 12.0, h = 2.5);
    translate([0, 0, -2.0]) cylinder(d = 6.0, h = 2.2);
    // 左右两根歪歪的小天线 + 顶端圆球
    for (sx = [-1, 1]) {
        rotate([0, sx * 28, 0]) {
            cylinder(d = 2.0, h = 18.0);
            translate([0, 0, 18.0]) sphere(d = 4.6);
        }
    }
}


// ==================== 6. 屏幕画面与旋钮预览 ====================
module tv_preview_details() {
    // 2.4 寸屏幕点亮画面示意 (暖色背景 + 爱心 + 纪念日文字)
    color("#1f2430")
        translate([scr_x, 1.8, scr_z])
            tv_box(scr_win_w, 0.6, scr_win_h, 2.5);
    // 模拟照片卡片区
    color("#ff8fa3")
        translate([scr_x - 10.0, 1.6, scr_z + 2.0])
            tv_box(20.0, 0.4, 24.0, 2.0);
    // 右侧情话与天数文字示意
    color("#fff5f7")
        translate([scr_x + 3.0, 1.65, scr_z + 6.0])
            rotate([90, 0, 0])
                linear_extrude(0.2)
                    text("LOVE", size = 4.8, font = "Liberation Sans:style=Bold");
    color("#ffd166")
        translate([scr_x + 3.0, 1.65, scr_z - 3.5])
            rotate([90, 0, 0])
                linear_extrude(0.2)
                    text("520d", size = 4.5, font = "Liberation Sans:style=Bold");

    // 右上角复古旋钮帽
    color(c_knob())
        translate([knob_x, -6.5, knob_z])
            rotate([-90, 0, 0]) {
                cylinder(d1 = 15.0, d2 = 16.0, h = 7.5);
            }
    color("#ffffff")
        translate([knob_x - 0.6, -6.7, knob_z + 2.5])
            cube([1.2, 0.3, 4.2]);
}


// ==================== 7. 渲染分发 ====================
if (show_which == "tv_body") {
    rotate([-90, 0, 0]) tv_body();
} else if (show_which == "back_cover") {
    rotate([90, 0, 0]) back_cover();
} else if (show_which == "antenna_ears") {
    antenna_ears();
} else if (show_which == "assembled") {
    color(c_body()) tv_body();
    color(c_bezel()) front_bezel_frame();
    translate([0, tv_d - 3.0 + explode_gap, 0])
        color(c_body()) back_cover();
    if (show_antennas) {
        translate([0, 14.0, tv_h / 2])
            color(c_leg()) antenna_ears();
    }
    if (show_screen_preview) {
        tv_preview_details();
    }
}
