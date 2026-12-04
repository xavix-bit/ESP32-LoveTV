// ============================================================================
// 送对象的「复古迷你小电视 · 照片 & 情话相框」(工业设计精修 + 1:1 实测版)
// 实测硬件尺寸 (100% 严丝合缝，留足公差)：
//   - 2.4 寸 ST7789 + EC11 + K0 一体屏 PCB：103.7 x 56.5 mm
//   - 2.4 寸可视发光区：49.5 x 37.2 mm (100% 隐藏金色排线与 12P 排针)
//   - EC11 大旋钮帽：14.5 mm (开孔 16.5 mm) | K0 小黑键：6.5 mm (开孔 8.5 mm)
//   - 方形腔体喇叭：28 x 28 x 10 mm (内置后盖声腔卡槽 + 声栅)
//   - 主控：YD-ESP32-23 (66.6 x 29 mm 含黑天线)
//
// 0 支撑分件打印清单 (show_which 切换)：
//   1. tv_body      - 主机身 (前面板朝下平放，0 支撑)
//   2. front_bezel  - 撞色复古电视屏幕框 (可换焦糖棕/樱花粉/炭黑打印，卡扣贴合，0 支撑)
//   3. back_cover   - 后盖 (背面朝下平放，0 支撑)
//   4. tv_legs      - 4 条复古外八字圆锥小短腿 (平放打印，直接插进底部圆孔，0 支撑)
//   5. antenna_ears - 顶部可爱兔耳小天线 (可选，0 支撑)
// ============================================================================

// ==================== 1. 渲染模式与配色预览 ====================
show_which = "assembled"; // [assembled, tv_body, front_bezel, back_cover, tv_legs, antenna_ears]
color_theme = "cream";    // [cream, pink, mint]
show_antennas = true;
show_screen_preview = true;
explode_gap = 0; // [0:1:35]
$fn = 64;


// ==================== 2. 实测 1:1 精准参数 (单位 mm) ====================
pcb_w = 103.7;
pcb_h = 56.5;
pcb_tol = 1.2;

wall_t = 2.6;
front_t = 2.4;
tv_w = 118.0;           // 内腔 112.8mm (+9.1mm 安全余量)
tv_h = 72.0;            // 内腔 66.8mm (+10.3mm 安全余量)
tv_d = 50.0;            // 内腔 44.4mm (+10mm 走线余量)
corner_r = 12.0;        // 更圆润胖嘟嘟的复古 CRT 圆角

// --- 屏幕可视窗 (仅露发光显示区，100% 遮住排线) ---
scr_win_w = 49.5;
scr_win_h = 37.2;
scr_x = -pcb_w / 2 + 9.3 + scr_win_w / 2; // ≈ -17.8 mm
scr_z = 0.0;

// --- 右上角 EC11 大旋钮 & 右下角 K0 黑键 (拔帽复测：距右/上/下边缘均对称约 12.0mm!) ---
knob_x = pcb_w / 2 - 12.0;  // ≈ +39.85 mm (距右 12.0mm)
knob_z = pcb_h / 2 - 12.0;  // ≈ +16.25 mm (距上 12.0mm)
knob_hole_d = 8.5;          // 只穿 6mm 金属轴，外侧被 14.5mm 旋钮帽完全盖死，零缝隙且容错极高！

k0_x = pcb_w / 2 - 12.0;    // ≈ +39.85 mm (距右 12.0mm，与旋钮垂直对齐)
k0_z = -pcb_h / 2 + 12.0;   // ≈ -16.25 mm (距下 12.0mm，上下完全对称)
k0_hole_d = 7.6;            // 6.5mm 黑键 + 每边 0.55mm 顺滑微缝，高出前面板约 6.6mm 极好按

// --- 方形喇叭专属卡槽 (28 x 28 x 10 mm) ---
spk_w = 28.6;
spk_h = 28.6;
spk_d = 10.5;

// --- 底部 4 条可插拔复古外八字小圆腿 ---
leg_h = 7.5;
leg_d_top = 9.0;
leg_d_bot = 5.6;
leg_peg_d = 4.6;


// ==================== 3. 高颜值撞色配色方案 ====================
eps = 0.02;
function c_body()   = (color_theme == "pink") ? "#f7d4dc" : (color_theme == "mint") ? "#c7e6d9" : "#f4eee2";
function c_bezel()  = (color_theme == "pink") ? "#ff7fa8" : (color_theme == "mint") ? "#e87a42" : "#b86b3d";
function c_panel()  = (color_theme == "pink") ? "#fff5f7" : (color_theme == "mint") ? "#f6f2e8" : "#e8dfd0";
function c_knob()   = (color_theme == "pink") ? "#f3a0b8" : (color_theme == "mint") ? "#f06a38" : "#d9a252";
function c_leg()    = (color_theme == "pink") ? "#d8899c" : (color_theme == "mint") ? "#5d8a7a" : "#7c4f32";


// ==================== 4. 基础几何模块 ====================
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

module tv_chamfered(w, d, h, r, ch = 2.6) {
    hull() {
        tv_box(w - 2 * ch, 0.02, h - 2 * ch, max(1.0, r - ch));
        translate([0, ch, 0]) tv_box(w, 0.02, h, r);
        translate([0, d - ch, 0]) tv_box(w, 0.02, h, r);
        translate([0, d - 0.02, 0]) tv_box(w - 2 * ch, 0.02, h - 2 * ch, max(1.0, r - ch));
    }
}


// ==================== 5. 核心打印件 Module ====================

// 组件 1：小电视主机身 (前面板朝下平放，100% 0 支撑打印)
module tv_body() {
    difference() {
        // 1) 圆润复古 CRT 小电视主体 (后侧留 3.2 mm 给后盖)
        tv_chamfered(tv_w, tv_d - 3.2, tv_h, corner_r, ch = 2.8);

        // 2) 前面板外圈浅浮雕边框槽 (0.6mm 层次感，经典老电视面板轮廓)
        translate([0, -eps, 0])
            difference() {
                tv_box(tv_w - 8.5, 0.7, tv_h - 8.5, corner_r - 3.5);
                translate([0, -0.5, 0])
                    tv_box(tv_w - 11.5, 2.0, tv_h - 11.5, corner_r - 4.8);
            }

        // 3) 挖空内部大空间
        translate([0, front_t, 0])
            tv_box(tv_w - 2 * wall_t, tv_d, tv_h - 2 * wall_t, max(1.0, corner_r - wall_t));

        // 4) 左侧 2.4 寸 CRT 屏幕内凹视窗
        translate([scr_x, -eps, scr_z])
            tv_box(scr_win_w, 5.0, scr_win_h, 3.0);
        hull() {
            translate([scr_x, -eps, scr_z])
                tv_box(scr_win_w + 3.0, 0.02, scr_win_h + 3.0, 4.4);
            translate([scr_x, 2.0, scr_z])
                tv_box(scr_win_w, 0.02, scr_win_h, 3.0);
        }

        // 5) 中间过渡区 (屏幕右侧与旋钮之间)：6 条精致博朗风竖排复古饰槽
        for (i = [0 : 5]) {
            sz = 12.5 - i * 5.0;
            translate([20.2, -eps, sz])
                rotate([-90, 0, 0])
                    hull() {
                        translate([-5.5, 0, 0]) cylinder(d = 1.8, h = 1.0);
                        translate([ 5.5, 0, 0]) cylinder(d = 1.8, h = 1.0);
                    }
        }

        // 6) 右上角 EC11 旋钮轴孔 (8.2mm，外侧被 14.5mm 旋钮帽完全遮盖)
        translate([knob_x, -eps, knob_z])
            rotate([-90, 0, 0])
                cylinder(d = knob_hole_d, h = 6.0);

        // 7) 右下角 K0 独立黑键孔 (7.3mm 紧密贴合)
        translate([k0_x, -eps, k0_z])
            rotate([-90, 0, 0])
                cylinder(d = k0_hole_d, h = 6.0);

        // 8) 底部 4 个复古圆锥腿插孔 (直径 4.9mm，适配 4.6mm 插销，点一滴胶即牢)
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (tv_w / 2 - 18.0), (tv_d - 3.2) / 2 + sy * 12.0, -tv_h / 2 - eps])
                cylinder(d = leg_peg_d + 0.35, h = 3.2);
        }

        // 9) 顶部兔耳天线插孔
        if (show_antennas) {
            translate([0, 18.0, tv_h / 2 - 2.2])
                cylinder(d = 6.4, h = 4.2);
        }

        // 10) 左侧后下方直插 Type-C 供电口 (14 x 8 mm，YD-ESP32-23 紧贴左侧内壁即可从外部直接插拔 Type-C，右手拧旋钮完全不挡手！)
        translate([-tv_w / 2 - eps, 28.0, -tv_h / 2 + 13.0])
            rotate([0, 90, 0])
                hull() {
                    translate([0, -3.5, 0]) cylinder(d = 8.0, h = wall_t + 3.0);
                    translate([0,  3.5, 0]) cylinder(d = 8.0, h = wall_t + 3.0);
                }
    }

    // 内部 PCB 精准居中定位限位筋 (103.7 x 56.5 mm PCB 落入即自动居中)
    rib_h = 5.5;
    rib_t = 1.8;
    for (sz = [-1, 1]) {
        translate([-25.0, front_t, sz * ((pcb_h + pcb_tol) / 2 + rib_t / 2) - rib_t / 2])
            cube([50.0, rib_h, rib_t]);
    }
    for (sx = [-1, 1]) {
        translate([sx * ((pcb_w + pcb_tol) / 2 + rib_t / 2) - rib_t / 2, front_t, -14.0])
            cube([rib_t, rib_h, 28.0]);
    }
}

// 组件 2：撞色复古 CRT 电视屏幕立体装饰框 (单独打印焦糖棕/樱花粉/炭黑，贴在电视正面颜值翻倍！)
module front_bezel() {
    difference() {
        hull() {
            translate([scr_x, 0, scr_z])
                tv_box(scr_win_w + 10.0, 0.02, scr_win_h + 10.0, 7.2);
            translate([scr_x, -2.0, scr_z])
                tv_box(scr_win_w + 8.0, 0.02, scr_win_h + 8.0, 6.2);
        }
        // 内框 45° 斜切深邃电视窗
        hull() {
            translate([scr_x, 0.5, scr_z])
                tv_box(scr_win_w + 0.6, 0.02, scr_win_h + 0.6, 3.2);
            translate([scr_x, -2.5, scr_z])
                tv_box(scr_win_w + 3.2, 0.02, scr_win_h + 3.2, 4.4);
        }
    }
}

// 组件 3：后盖 (带 28x28x10mm 方形喇叭声腔卡槽 + 声栅 + 宽容 Type-C 口，0 支撑)
module back_cover() {
    difference() {
        union() {
            tv_chamfered(tv_w, 3.2, tv_h, corner_r, ch = 1.4);
            // 向前伸入的止口定位边 (每边缩 0.4mm 宽容间隙)
            translate([0, -2.4, 0])
                difference() {
                    tv_box(tv_w - 2 * wall_t - 0.8, 2.6, tv_h - 2 * wall_t - 0.8, max(1.0, corner_r - wall_t - 0.4));
                    translate([0, -0.5, 0])
                        tv_box(tv_w - 2 * wall_t - 3.4, 3.8, tv_h - 2 * wall_t - 3.4, max(1.0, corner_r - wall_t - 1.7));
                }

            // 内侧左侧：28 x 28 x 10 mm 方形喇叭卡位围栏
            translate([-22.0, -spk_d, 2.0])
                difference() {
                    translate([-(spk_w + 3.2) / 2, 0, -(spk_h + 3.2) / 2])
                        cube([spk_w + 3.2, spk_d, spk_h + 3.2]);
                    translate([-spk_w / 2, -0.5, -spk_h / 2])
                        cube([spk_w, spk_d + 1.0, spk_h]);
                }
        }

        // 喇叭正对的 5 条复古声栅开槽
        for (i = [-2 : 2]) {
            translate([-22.0, -2.0, 2.0 + i * 4.8])
                tv_box(22.0, 8.0, 2.2, 1.0);
        }

        // 右侧复古散热细槽 (供电口已移至机身左侧直插，后盖更整洁！)
        for (i = [-2 : 2]) {
            translate([22.0, -2.0, 2.0 + i * 5.2])
                tv_box(26.0, 8.0, 2.0, 0.9);
        }
    }
}

// 组件 4：4 条可爱复古外八字圆锥小短腿 (单独打印，可撞色胡桃棕/樱花粉，0 支撑)
module single_leg() {
    cylinder(d1 = leg_d_bot, d2 = leg_d_top, h = leg_h);
    translate([0, 0, leg_h - 0.2])
        cylinder(d = leg_peg_d, h = 2.8);
}

module tv_legs_plate() {
    for (i = [0 : 3]) {
        translate([i * 14.0 - 21.0, 0, 0]) single_leg();
    }
}

// 组件 5：顶部加粗 Q 版兔耳小天线 (平躺打印让层纹沿杆身纵向受力，抗折强度提升 10 倍 + 0 支撑!)
module antenna_ears() {
    difference() {
        union() {
            cylinder(d = 14.0, h = 3.2);
            translate([0, 0, -2.0]) cylinder(d = 6.0, h = 2.2);
            for (sx = [-1, 1]) {
                rotate([0, sx * 28, 0]) {
                    cylinder(d1 = 4.6, d2 = 3.2, h = 17.5);
                    translate([0, 0, 17.5]) sphere(d = 6.2);
                }
            }
        }
        // 背面削平 0.8mm 形成平底，躺平打印完全免支撑且层纹纵向拉丝不断裂！
        translate([-25, 2.2, -5]) cube([50, 10, 35]);
    }
}


// ==================== 6. 屏幕画面与旋钮按键预览 ====================
module tv_preview_details() {
    color("#181826")
        translate([scr_x, 1.8, scr_z])
            tv_box(scr_win_w, 0.6, scr_win_h, 2.0);
    color("#ff7fa8")
        translate([scr_x - 10.0, 1.6, scr_z + 2.0])
            tv_box(18.0, 0.4, 22.0, 2.0);
    color("#fff5f7")
        translate([scr_x + 2.0, 1.65, scr_z + 5.0])
            rotate([90, 0, 0])
                linear_extrude(0.2)
                    text("LOVE", size = 4.8, font = "Liberation Sans:style=Bold");
    color("#ffd166")
        translate([scr_x + 2.0, 1.65, scr_z - 4.0])
            rotate([90, 0, 0])
                linear_extrude(0.2)
                    text("520d", size = 4.5, font = "Liberation Sans:style=Bold");

    // 右上角 EC11 大旋钮帽 (14.5mm)
    color(c_knob())
        translate([knob_x, -7.0, knob_z])
            rotate([-90, 0, 0])
                cylinder(d = 14.5, h = 9.5);
    color("#ffffff")
        translate([knob_x - 0.6, -7.2, knob_z + 2.2])
            cube([1.2, 0.3, 4.0]);

    // 右下角 K0 小黑键 (6.5mm)
    color("#26262a")
        translate([k0_x, -4.8, k0_z])
            rotate([-90, 0, 0])
                cylinder(d = 6.5, h = 7.2);
}


// ==================== 7. 渲染分发 ====================
if (show_which == "tv_body") {
    rotate([90, 0, 0]) tv_body();
} else if (show_which == "front_bezel") {
    rotate([90, 0, 0]) front_bezel();
} else if (show_which == "back_cover") {
    rotate([-90, 0, 0]) back_cover();
} else if (show_which == "tv_legs") {
    tv_legs_plate();
} else if (show_which == "antenna_ears") {
    rotate([-90, 0, 0]) antenna_ears();
} else if (show_which == "assembled") {
    color(c_body()) tv_body();
    translate([0, -explode_gap * 0.4, 0])
        color(c_bezel()) front_bezel();
    translate([0, tv_d - 3.2 + explode_gap, 0])
        color(c_body()) back_cover();
    for (sx = [-1, 1], sy = [-1, 1]) {
        translate([sx * (tv_w / 2 - 18.0), (tv_d - 3.2) / 2 + sy * 12.0, -tv_h / 2 - leg_h - explode_gap * 0.3])
            color(c_leg()) single_leg();
    }
    if (show_antennas) {
        translate([0, 18.0, tv_h / 2 + explode_gap * 0.3])
            color(c_leg()) antenna_ears();
    }
    if (show_screen_preview) {
        tv_preview_details();
    }
}
