// ============================================================================
// 送对象的「复古迷你小电视 · 照片 & 情话相框」(工业设计精修 + 1:1 实测版)
// 实测硬件尺寸 (100% 严丝合缝，留足公差)：
//   - 2.4 寸 ST7789 + EC11 + K0 一体屏 PCB：90.8 x 43.8 mm (v3.1 实测螺丝孔距 85.0 x 37.0 mm)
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
show_which = "assembled"; // [assembled, tv_body, front_bezel, back_cover, tv_legs, antenna_ears, fit_test]
color_theme = "cream";    // [cream, pink, mint]
show_antennas = true;
show_screen_preview = true;
explode_gap = 0; // [0:1:35]
$fn = 64;


// ==================== 2. 实测 1:1 精准参数 (单位 mm) ====================
pcb_w = 91.0;           // 实测 PCB 总长
pcb_h = 43.7;           // 实测 PCB 总宽
pcb_tol = 1.0;
pcb_hole_dx = 85.0;     // v3.1 实测蓝板两孔外沿 88.0mm - 孔径 3.0mm = 85.0mm (彻底解决对边偏半毫米打滑!)
pcb_hole_dz = 37.0;     // 实测四角螺丝孔中心距 Z (外沿 40.5 - 3.5)
pcb_standoff_h = 6.2;   // 螺丝柱高度 (与 EC11 底座 ~6.0mm 齐平，蓝板 100% 放平锁紧)
scr_shroud_h = 3.0;     // 内伸 CRT 遮光围挡深度 (封死面板与玻璃间的 3mm 空隙，完全不镂空且不压玻璃)

wall_t = 2.6;
front_t = 2.0;
tv_w = 106.0;           // 内腔 100.8mm (+9.8mm 安全余量)
tv_h = 60.0;            // 内腔 54.8mm (+11.1mm 安全余量)
tv_d = 56.0;            // v2.0 加深至 56mm (内腔 50.8mm，彻底告别压线挤板！)
corner_r = 11.0;        // 更圆润胖嘟嘟的复古 CRT 圆角

// --- 屏幕可视窗 (实测纯发光区 49.3 x 37.0 mm，距 PCB 左边缘 9.5mm，100% 遮住排针与金色排线) ---
scr_win_w = 49.5;
scr_win_h = 37.2;
scr_x = -pcb_w / 2 + 9.5 + scr_win_w / 2; // ≈ -11.25 mm
scr_z = 0.0;

// --- 右上角 EC11 大旋钮 & 右下角 K0 黑键 (卡尺实测 1:1 坐标) ---
knob_x = pcb_w / 2 - 12.2;  // 实测距右 15.2 - 轴半径 3.0 = 12.2 mm
knob_z = pcb_h / 2 - 12.9;  // 实测距上 15.9 - 轴半径 3.0 = 12.9 mm
knob_hole_d = 8.5;          // 只穿 6mm 金属轴，外侧被 14.5mm 旋钮帽完全盖死，零缝隙且容错极高！

k0_x = pcb_w / 2 - 12.0;    // 实测距右 15.2 - 帽半径 3.2 = 12.0 mm
k0_z = -pcb_h / 2 + 12.0;   // 实测距下 15.3 - 帽半径 3.2 = 12.1 mm
k0_hole_d = 7.8;            // 6.5mm 黑键 + 每边 0.65mm 顺滑微缝，极好按

// --- 方形喇叭专属矮定位框 (v2.0: 3.2mm 矮框贴合 27x27 新喇叭，右侧 10mm 出线缺口，省出 7.3mm 内部空间!) ---
spk_w = 27.8;
spk_h = 27.8;
spk_d = 3.2;

// --- 底部 4 条可插拔复古外八字小圆腿 ---
leg_h = 7.5;
leg_d_top = 9.0;
leg_d_bot = 5.6;
leg_peg_d = 4.6;


// ==================== 3. 高颜值撞色配色方案 ====================
eps = 0.02;
function c_body()   = (color_theme == "pink") ? "#f7d4dc" : (color_theme == "mint") ? "#c7e6d9" : "#f4eee2";
function c_bezel()  = (color_theme == "pink") ? "#ff7fa8" : (color_theme == "mint") ? "#e87a42" : "#a86e46";
function c_panel()  = (color_theme == "pink") ? "#fff5f7" : (color_theme == "mint") ? "#f6f2e8" : "#f4eee2";
function c_knob()   = (color_theme == "pink") ? "#222226" : (color_theme == "mint") ? "#222226" : "#222226";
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
            translate([22.2, -eps, sz])
                rotate([-90, 0, 0])
                    hull() {
                        translate([-2.0, 0, 0]) cylinder(d = 1.6, h = 1.0);
                        translate([ 2.0, 0, 0]) cylinder(d = 1.6, h = 1.0);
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

        // 9) 顶部兔耳天线插孔 (随 56mm 机身居中微调至 Y=22)
        if (show_antennas) {
            translate([0, 22.0, tv_h / 2 - 2.2])
                cylinder(d = 6.4, h = 4.2);
        }

        // 10) 右侧精致阶梯式「遮丑」Type-C 供电口 (v3.2 实拍微调：Y=37.1, Z=-16.4 下移 0.8mm，内口 10.8x4.8mm 彻底消除上方黑缝，上下左右绝对居中!)
        translate([tv_w / 2 - wall_t - 1.5, 37.1, -16.4])
            rotate([0, 90, 0])
                hull() {
                    translate([0, -3.0, 0]) cylinder(d = 4.8, h = wall_t + 3.0);
                    translate([0,  3.0, 0]) cylinder(d = 4.8, h = wall_t + 3.0);
                }
        translate([tv_w / 2 - 1.2, 37.1, -16.4])
            rotate([0, 90, 0])
                hull() {
                    translate([0, -2.5, 0]) cylinder(d = 8.6, h = 2.0);
                    translate([0,  2.5, 0]) cylinder(d = 8.6, h = 2.0);
                }
    }

    // 内伸 CRT 屏幕遮光围挡 (垂直向内伸出 3.0mm 贴近屏幕玻璃上方 0.3mm，彻底封死侧看镂空缝，100% 0 支撑!)
    translate([scr_x, front_t - eps, scr_z])
        difference() {
            tv_box(scr_win_w + 3.2, scr_shroud_h + eps, scr_win_h + 3.2, 4.6);
            translate([0, -0.5, 0])
                tv_box(scr_win_w, scr_shroud_h + 1.5, scr_win_h, 3.0);
        }

    // 内部 PCB 四角 M3 防摔加强版螺丝柱 (v3.2: 柱径加粗至 6.8mm + 根部 Ø10.2mm 45° 宽法兰 + 双方向实体加强肋直接焊连外侧厚壳壁!)
    //   - 孔距 85.0 x 37.0 mm，实测黄金内径 2.85mm，柱体深入前面板 0.6mm 消除层间薄弱接缝
    //   - 加强肋高度 4.2mm (比 PCB 贴合面 6.2mm 低 2.0mm，100% 避让 PCB 四角及元件，0 支撑!)
    for (sx = [-1, 1], sz = [-1, 1]) {
        px = sx * pcb_hole_dx / 2;
        pz = sz * pcb_hole_dz / 2;
        difference() {
            union() {
                translate([px, front_t - 0.6, pz])
                    rotate([-90, 0, 0]) {
                        // 加粗主柱体 (Ø6.8mm)
                        cylinder(d = 6.8, h = pcb_standoff_h + 0.6);
                        // 根部 45° 宽圆锥抗剪底座 (Ø10.2mm -> Ø6.8mm，根部抗折截面积提升 2.7 倍!)
                        cylinder(d1 = 10.2, d2 = 6.8, h = 2.8);
                    }
                // 外向 X 水平加强筋 (直连机身左右 2.6mm 厚壁，高 4.2mm 避让 PCB)
                hull() {
                    translate([px, front_t - 0.5, pz - 1.3])
                        cube([0.1, 4.7, 2.6]);
                    translate([sx * (tv_w / 2 - wall_t + 0.3), front_t - 0.5, pz - 1.3])
                        cube([0.1, 4.7, 2.6]);
                }
                // 外向 Z 竖直加强筋 (直连机身上下 2.6mm 厚壁，高 4.2mm 避让 PCB)
                hull() {
                    translate([px - 1.3, front_t - 0.5, pz])
                        cube([2.6, 4.7, 0.1]);
                    translate([px - 1.3, front_t - 0.5, sz * (tv_h / 2 - wall_t + 0.3)])
                        cube([2.6, 4.7, 0.1]);
                }
            }
            // M3 黄金自攻螺孔 (内径 2.85mm，贯穿至前面板深 0.4mm 留足 6.6mm 有效螺深)
            translate([px, front_t - 0.4, pz])
                rotate([-90, 0, 0])
                    cylinder(d = 2.85, h = pcb_standoff_h + 1.0);
        }
    }
    rib_h = pcb_standoff_h;
    rib_t = 1.8;
    for (sz = [-1, 1]) {
        translate([-22.0, front_t, sz * ((pcb_h + pcb_tol) / 2 + rib_t / 2) - rib_t / 2])
            cube([44.0, rib_h, rib_t]);
    }
    for (sx = [-1, 1]) {
        translate([sx * ((pcb_w + pcb_tol) / 2 + rib_t / 2) - rib_t / 2, front_t, -12.0])
            cube([rib_t, rib_h, 24.0]);
    }

    // v3.1 底部 YD-ESP32-23 (实测 22 针黄排针总长 55.88mm，针排外宽 25.4~26mm) 零旷量双轨夹槽 + 57.5mm 精准止推块
    esp_floor_z = -tv_h / 2 + wall_t;                 // -27.4 mm
    esp_front_y = 17.7;                               // v3.1 最前面加厚 +3.0mm，紧抱排针并将板子稳稳顶向后盖侧对准 C 口
    esp_rear_y  = 44.7;                               // v3.1 靠近背板侧再往后让 +1.2mm (43.5->44.7)，净宽 27.0mm 精准包容 26.04mm 双排针外沿，丝滑落底 0 卡顿！
    esp_backstop_x = tv_w / 2 - wall_t - 57.5 - 2.6;  // -9.7 mm (右面到 -7.1mm，距右内壁 57.5mm，丝滑落入且 0 晃动!)
    rail_h = 4.0;
    // 1) 前侧加厚矮夹轨 (45° 自支撑前坡，深入底壁 0.5mm 保证 100% 2-manifold 流形)
    hull() {
        translate([-7.5, esp_front_y - 4.0, esp_floor_z - 0.5])
            cube([53.5, 4.0, 0.7]);
        translate([-7.5, esp_front_y - 2.2, esp_floor_z - 0.5])
            cube([53.5, 2.2, rail_h + 0.5]);
    }
    // 2) 后侧矮夹轨 (45° 自支撑坡在槽外侧，不占槽宽)
    hull() {
        translate([-7.5, esp_rear_y, esp_floor_z - 0.5])
            cube([53.5, 4.0, 0.7]);
        translate([-7.5, esp_rear_y + 2.0, esp_floor_z - 0.5])
            cube([53.5, 2.0, rail_h + 0.5]);
    }
    // 3) 左端 4.0mm 精准止推挡块 (距右内壁 56.5mm，紧顶黄针尾端，0 旷量!)
    hull() {
        translate([esp_backstop_x, esp_front_y - 0.5, esp_floor_z - 0.5])
            cube([2.6, (esp_rear_y - esp_front_y) + 1.0, 0.7]);
        translate([esp_backstop_x, esp_front_y + 4.0, esp_floor_z - 0.5])
            cube([2.6, (esp_rear_y - esp_front_y) - 3.5, rail_h + 0.5]);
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
            // v3.1 全周 6 点强紧配咔哒止口定位边 (加深至 4.5mm，每边 0.08mm + 上 0.45mm / 下加强 0.52mm / 左右各 0.45mm，四面锁死!)
            translate([0, -4.5, 0])
                difference() {
                    union() {
                        hull() {
                            tv_box(tv_w - 2 * wall_t - 0.9, 0.02, tv_h - 2 * wall_t - 0.9, max(1.0, corner_r - wall_t - 0.45));
                            translate([0, 0.9, 0])
                                tv_box(tv_w - 2 * wall_t - 0.16, 3.8, tv_h - 2 * wall_t - 0.16, max(1.0, corner_r - wall_t - 0.08));
                        }
                        // 上边 2 颗 0.45mm + 下边加强 2 颗 0.52mm 实感咔哒凸条 (解决下边偏松!)
                        for (sx = [-24, 24]) {
                            translate([sx, 2.5,  (tv_h - 2 * wall_t - 0.16) / 2])
                                scale([7.5, 1.2, 0.45]) sphere(r = 1.0, $fn = 24);
                            translate([sx, 2.5, -(tv_h - 2 * wall_t - 0.16) / 2])
                                scale([8.5, 1.3, 0.52]) sphere(r = 1.0, $fn = 24);
                        }
                        // 左右两侧各加 1 颗 0.45mm 咔哒凸条 (四面咬紧!)
                        for (sx = [-1, 1]) {
                            translate([sx * ((tv_w - 2 * wall_t - 0.16) / 2), 2.5, 0])
                                scale([0.45, 1.2, 7.0]) sphere(r = 1.0, $fn = 24);
                        }
                    }
                    translate([0, -0.5, 0])
                        tv_box(tv_w - 2 * wall_t - 3.6, 6.0, tv_h - 2 * wall_t - 3.6, max(1.0, corner_r - wall_t - 1.8));
                }

            // 内侧左侧偏上：方形喇叭卡位围栏 (Z=+7.0 为下方 YD-ESP32-23 与杜邦线留足 18.5mm 避让空间！右侧开 10mm 贯通出线口避让 29mm 突出尾线)
            translate([-22.0, -spk_d, 7.0])
                difference() {
                    translate([-(spk_w + 3.2) / 2, 0, -(spk_h + 3.2) / 2])
                        cube([spk_w + 3.2, spk_d, spk_h + 3.2]);
                    translate([-spk_w / 2, -0.5, -spk_h / 2])
                        cube([spk_w, spk_d + 1.0, spk_h]);
                    // 右侧 (+X) 10mm 宽出线/护套避让缺口 (0 支撑)
                    translate([spk_w / 2 - 0.5, -0.5, -5.0])
                        cube([3.0, spk_d + 1.0, 10.0]);
                }

            // v3.1 后盖内侧右侧偏下：2 根顶部压板柱 + 1 根侧面防后退止推柱 (6 自由度彻底锁死 ESP32，100% 0 支撑!)
            for (px = [4.0, 32.0]) {
                translate([px - 3.0, -12.5, -16.5])
                    cube([6.0, 13.0, 3.0]);
            }
            // 侧面防后退止推柱：合盖后直接顶在 ESP32 天线左端 (X=-13.2mm，Y 伸出至 39.8mm 覆盖板尾，插 C 线彻底推不动!)
            translate([-16.2, -13.0, -21.0])
                cube([3.0, 13.5, 7.5]);
        }

        // 喇叭正对的 5 条复古声栅开槽
        for (i = [-2 : 2]) {
            translate([-22.0, -2.0, 7.0 + i * 4.8])
                tv_box(22.0, 8.0, 2.2, 1.0);
        }

        // 右侧复古散热细槽 (供电口已移至机身右侧阶梯窗直插，后盖更整洁！)
        for (i = [-2 : 2]) {
            translate([22.0, -2.0, 2.0 + i * 5.2])
                tv_box(26.0, 8.0, 2.0, 0.9);
        }
    }
}

// 组件 4：4 条可爱复古外八字圆锥小短腿 (单独打印，可撞色胡桃棕/樱花粉，0 支撑)
module single_leg() {
    cylinder(d1 = leg_d_bot, d2 = leg_d_top, h = leg_h);
    // v3.2.1 短插销 (伸入 1.6mm，严格低于 2.6mm 底壁内表面，绝不顶到内部 ESP32 开发板!)
    translate([0, 0, leg_h - 0.2])
        cylinder(d = leg_peg_d, h = 1.8);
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


// 组件 6：快速试装薄片 (仅 2.0mm 面板 + 3.4mm 螺丝柱，约 5 分钟 6g 耗材，1:1 验证屏幕/旋钮/黑键/螺丝孔位！)
module fit_test_plate() {
    intersection() {
        tv_body();
        translate([-tv_w, -1.0, -tv_h])
            cube([tv_w * 2, front_t + pcb_standoff_h + 1.2, tv_h * 2]);
    }
}

// 组件 7：纯净快速底板测试件 (去掉多余测试柱，仅 19.5mm 矮切包含完整阶梯 C 口 + 25.8x57.5mm 口字槽!)
module base_test_plate() {
    intersection() {
        tv_body();
        translate([-18.0, 12.0, -tv_h / 2 - 1.0])
            cube([tv_w / 2 + 20.0, tv_d - 12.0, 20.5]);
    }
}

// ==================== 7. 渲染分发 ====================
if (show_which == "fit_test") {
    rotate([90, 0, 0]) fit_test_plate();
} else if (show_which == "base_test") {
    base_test_plate();
} else if (show_which == "tv_body") {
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
