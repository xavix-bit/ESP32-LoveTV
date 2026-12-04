// ============================================================================
// 送对象的「复古迷你小电视 · 照片 & 情话相框」(实测 1:1 精准版 Parametric OpenSCAD)
// 实测硬件尺寸：
//   - 2.4 寸 ST7789 + EC11 + K0 一体屏 PCB：103.7 x 56.5 mm
//   - 2.4 寸可视发光区：49.5 x 37.2 mm (彻底遮住金色排线与 12P 排针)
//   - EC11 大旋钮帽直径：14.5 mm (开孔 16.5 mm)
//   - K0 小黑键直径：6.5 mm (开孔 8.5 mm)
//   - 方形腔体喇叭：28 x 28 x 10 mm (内置后盖专属声腔卡槽 + 声栅)
//   - 主控：YD-ESP32-23 (ESP32-S3-N16R8) + 背面 Type-C 供电口
// ============================================================================

// ==================== 1. 渲染模式与配色预览 ====================
show_which = "assembled"; // [assembled, tv_body, back_cover, antenna_ears]
color_theme = "cream";    // [cream, pink, mint]
show_antennas = true;
show_screen_preview = true;
explode_gap = 0; // [0:1:35]
$fn = 64;


// ==================== 2. 实测 1:1 精准参数 (单位 mm) ====================
pcb_w = 103.7;          // 2.4 寸一体屏蓝色 PCB 实测总宽
pcb_h = 56.5;           // 2.4 寸一体屏蓝色 PCB 实测总高
pcb_tol = 1.2;          // 宽容 3D 打印公差 (每边 +0.6mm，绝不卡死)

wall_t = 2.6;           // 外壳侧壁厚
front_t = 2.4;          // 前面板厚度 (让屏幕更贴近视窗、K0 黑键露出更顺手)
tv_w = 118.0;           // 电视总宽 X (内腔 112.8mm，比 103.7mm PCB 宽出 9.1mm!)
tv_h = 72.0;            // 电视总高 Z (内腔 66.8mm，比 56.5mm PCB 高出 10.3mm!)
tv_d = 50.0;            // 电视总深 Y (内腔 44.4mm，屏幕10 + 主板14 + 喇叭10.5 = 34.5mm，富余 10mm 走线!)
corner_r = 9.0;         // 胖嘟嘟复古圆角

// --- 屏幕可视窗 (相对 PCB 中心 X=0, Z=0；左边缘到白框 6.8mm + 框边 2.5mm = 9.3mm) ---
scr_win_w = 49.5;       // 仅露发光显示区，100% 隐藏下方金色排线
scr_win_h = 37.2;
scr_x = -pcb_w / 2 + 9.3 + scr_win_w / 2; // ≈ -17.8 mm
scr_z = 0.0;

// --- 右上角 EC11 大旋钮 (实测帽径 14.5mm，中心距右 11.2mm，距上 12.2mm) ---
knob_x = pcb_w / 2 - 11.2;  // ≈ +40.65 mm
knob_z = pcb_h / 2 - 12.2;  // ≈ +16.05 mm
knob_hole_d = 16.5;         // 14.5mm + 2.0mm 装饰间隙，顺滑绝不蹭壳

// --- 右下角 K0 独立黑键 (实测键径 6.5mm，中心距右 11.7mm，距下 14.2mm) ---
k0_x = pcb_w / 2 - 11.7;    // ≈ +40.15 mm
k0_z = -pcb_h / 2 + 14.2;   // ≈ -14.05 mm
k0_hole_d = 8.5;            // 6.5mm + 2.0mm 顺滑间隙

// --- 方形喇叭专属卡槽 (实测 28 x 28 x 10 mm) ---
spk_w = 28.6;
spk_h = 28.6;
spk_d = 10.5;

// --- 底部 45° 无支撑复古小短脚 ---
leg_h = 5.5;


// ==================== 3. 配色方案 ====================
eps = 0.02;
function c_body()  = (color_theme == "pink") ? "#f4c6ce" : (color_theme == "mint" ? "#b8dfd0" : "#f2ece1");
function c_bezel() = (color_theme == "pink") ? "#faf6f0" : (color_theme == "mint" ? "#f6f2e8" : "#c97b4b");
function c_knob()  = (color_theme == "pink") ? "#e8a598" : (color_theme == "mint" ? "#f06a38" : "#d9a760");
function c_leg()   = (color_theme == "pink") ? "#d48a98" : (color_theme == "mint" ? "#6b9687" : "#8c5a3c");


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

module tv_chamfered(w, d, h, r, ch = 2.0) {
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
        union() {
            // 1) 圆润复古小电视主体 (后侧留 3.2 mm 给后盖)
            tv_chamfered(tv_w, tv_d - 3.2, tv_h, corner_r, ch = 2.2);

            // 2) 底部 2 条前后贯穿复古雪橇脚 (前面板朝下打印时完全贴合底板、45°自支撑，0 悬垂!)
            for (sx = [-1, 1]) {
                hull() {
                    translate([sx * (tv_w / 2 - 18.0), 4.0, -tv_h / 2 + 1.0])
                        cube([14.0, tv_d - 12.0, 2.0], center = false);
                    translate([sx * (tv_w / 2 - 16.0), 6.0, -tv_h / 2 - leg_h])
                        cube([10.0, tv_d - 16.0, 1.5], center = false);
                }
            }
        }

        // 挖空内部大空间
        translate([0, front_t, 0])
            tv_box(tv_w - 2 * wall_t, tv_d, tv_h - 2 * wall_t, max(1.0, corner_r - wall_t));

        // 左侧 2.4 寸 CRT 屏幕内凹视窗 (精准仅露发光区，遮住排线)
        translate([scr_x, -eps, scr_z])
            tv_box(scr_win_w, 5.0, scr_win_h, 2.8);
        hull() {
            translate([scr_x, -eps, scr_z])
                tv_box(scr_win_w + 3.2, 0.02, scr_win_h + 3.2, 4.2);
            translate([scr_x, 2.2, scr_z])
                tv_box(scr_win_w, 0.02, scr_win_h, 2.8);
        }

        // 右上角 EC11 大旋钮过孔 (16.5mm)
        translate([knob_x, -eps, knob_z])
            rotate([-90, 0, 0])
                cylinder(d = knob_hole_d, h = 6.0);

        // 右下角 K0 独立黑键过孔 (8.5mm)
        translate([k0_x, -eps, k0_z])
            rotate([-90, 0, 0])
                cylinder(d = k0_hole_d, h = 6.0);

        // 顶部兔耳天线插孔 (可拔插)
        if (show_antennas) {
            translate([0, 16.0, tv_h / 2 - 2.2])
                cylinder(d = 6.4, h = 4.2);
        }
    }

    // 内部 PCB 精准居中定位限位筋 (103.7 x 56.5 mm PCB 放进去自动居中锁死不偏移!)
    rib_h = 5.5;
    rib_t = 1.8;
    // 上下限位筋
    for (sz = [-1, 1]) {
        translate([-25.0, front_t, sz * ((pcb_h + pcb_tol) / 2 + rib_t / 2) - rib_t / 2])
            cube([50.0, rib_h, rib_t]);
    }
    // 左右限位筋
    for (sx = [-1, 1]) {
        translate([sx * ((pcb_w + pcb_tol) / 2 + rib_t / 2) - rib_t / 2, front_t, -14.0])
            cube([rib_t, rib_h, 28.0]);
    }
}

// 组件 2：后盖 (带 28x28x10mm 方形喇叭专属卡槽 + 声栅 + Type-C 供电口，平放 0 支撑)
module back_cover() {
    difference() {
        union() {
            tv_chamfered(tv_w, 3.2, tv_h, corner_r, ch = 1.2);
            // 向前伸入的止口定位边 (每边留 0.4mm 宽容间隙，FDM 打印绝不发紧)
            translate([0, -2.4, 0])
                difference() {
                    tv_box(tv_w - 2 * wall_t - 0.8, 2.6, tv_h - 2 * wall_t - 0.8, max(1.0, corner_r - wall_t - 0.4));
                    translate([0, -0.5, 0])
                        tv_box(tv_w - 2 * wall_t - 3.4, 3.8, tv_h - 2 * wall_t - 3.4, max(1.0, corner_r - wall_t - 1.7));
                }

            // 内侧左侧：28 x 28 x 10 mm 方形喇叭卡位围栏 (放进去点一点 B-7000 胶即稳固)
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

        // 下方偏右：宽容 Type-C 供电/穿线口 (14 x 8 mm，既可直接插线也可内部插好后穿出)
        translate([22.0, -2.0, -tv_h / 2 + 11.0])
            tv_box(14.0, 8.0, 8.0, 2.5);

        // 右上方散热细槽
        for (i = [-1, 0, 1]) {
            translate([22.0, -2.0, 12.0 + i * 5.0])
                tv_box(26.0, 8.0, 2.0, 0.9);
        }
    }
}

// 组件 3：顶部可爱兔耳小天线 (单独打印插入顶部圆孔)
module antenna_ears() {
    cylinder(d = 12.0, h = 2.5);
    translate([0, 0, -2.0]) cylinder(d = 6.0, h = 2.2);
    for (sx = [-1, 1]) {
        rotate([0, sx * 28, 0]) {
            cylinder(d = 2.2, h = 18.0);
            translate([0, 0, 18.0]) sphere(d = 4.8);
        }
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
        translate([knob_x, -6.5, knob_z])
            rotate([-90, 0, 0])
                cylinder(d = 14.5, h = 9.0);
    color("#ffffff")
        translate([knob_x - 0.6, -6.7, knob_z + 2.2])
            cube([1.2, 0.3, 4.0]);

    // 右下角 K0 小黑键 (6.5mm)
    color("#26262a")
        translate([k0_x, -4.5, k0_z])
            rotate([-90, 0, 0])
                cylinder(d = 6.5, h = 7.0);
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
    translate([0, tv_d - 3.2 + explode_gap, 0])
        color(c_body()) back_cover();
    if (show_antennas) {
        translate([0, 16.0, tv_h / 2])
            color(c_leg()) antenna_ears();
    }
    if (show_screen_preview) {
        tv_preview_details();
    }
}
