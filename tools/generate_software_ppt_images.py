from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_SHAPE
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
IMG_DIR = ROOT / "FILE" / "答辩PPT" / "图片" / "软件部分"
OUT_PATH = ROOT / "FILE" / "答辩PPT" / "软件部分_图片重制版.pptx"

BG = RGBColor(247, 247, 243)
TITLE = RGBColor(18, 40, 35)
ACCENT = RGBColor(39, 101, 85)
ACCENT_SOFT = RGBColor(223, 238, 232)
TEXT = RGBColor(54, 66, 61)
MUTED = RGBColor(100, 114, 109)
WHITE = RGBColor(255, 255, 255)
LINE = RGBColor(193, 208, 202)


def set_bg(slide):
    fill = slide.background.fill
    fill.solid()
    fill.fore_color.rgb = BG


def add_top_bar(slide):
    bar = slide.shapes.add_shape(
        MSO_SHAPE.RECTANGLE, Inches(0), Inches(0), Inches(13.333), Inches(0.12)
    )
    bar.fill.solid()
    bar.fill.fore_color.rgb = ACCENT
    bar.line.fill.background()


def add_title(slide, title, subtitle):
    add_top_bar(slide)
    tb = slide.shapes.add_textbox(Inches(0.48), Inches(0.28), Inches(8.4), Inches(0.5))
    p = tb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.bold = True
    r.font.size = Pt(25)
    r.font.color.rgb = TITLE

    sb = slide.shapes.add_textbox(Inches(0.5), Inches(0.82), Inches(10.4), Inches(0.3))
    p = sb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = subtitle
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(11)
    r.font.color.rgb = MUTED


def add_footer(slide, text="FOC 软件部分"):
    tb = slide.shapes.add_textbox(Inches(11.2), Inches(7.0), Inches(1.6), Inches(0.2))
    p = tb.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.RIGHT
    r = p.add_run()
    r.text = text
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(9)
    r.font.color.rgb = MUTED


def add_bullet_box(slide, x, y, w, h, header, items):
    box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    box.fill.solid()
    box.fill.fore_color.rgb = WHITE
    box.line.color.rgb = LINE
    box.line.width = Pt(1.0)
    tf = box.text_frame
    tf.clear()
    tf.word_wrap = True
    tf.margin_left = Pt(10)
    tf.margin_right = Pt(10)
    tf.margin_top = Pt(8)
    tf.margin_bottom = Pt(8)

    p = tf.paragraphs[0]
    r = p.add_run()
    r.text = header
    r.font.name = "Microsoft YaHei"
    r.font.bold = True
    r.font.size = Pt(15)
    r.font.color.rgb = ACCENT
    p.space_after = Pt(8)

    for item in items:
        p = tf.add_paragraph()
        p.text = item
        p.level = 0
        p.bullet = True
        p.space_after = Pt(7)
        p.font.name = "Microsoft YaHei"
        p.font.size = Pt(14)
        p.font.color.rgb = TEXT


def add_note(slide, x, y, w, h, text):
    box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    box.fill.solid()
    box.fill.fore_color.rgb = ACCENT_SOFT
    box.line.color.rgb = ACCENT_SOFT
    tf = box.text_frame
    tf.clear()
    tf.word_wrap = True
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(12.5)
    r.font.bold = True
    r.font.color.rgb = TITLE


def add_image_with_frame(slide, path, x, y, w=None, h=None):
    frame = slide.shapes.add_shape(
        MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE,
        x - Inches(0.05),
        y - Inches(0.05),
        (w or Inches(1)) + Inches(0.10),
        (h or Inches(1)) + Inches(0.10),
    )
    frame.fill.solid()
    frame.fill.fore_color.rgb = WHITE
    frame.line.color.rgb = LINE
    frame.line.width = Pt(1.0)
    slide.shapes.add_picture(str(path), x, y, width=w, height=h)


def build_slide(prs, title, subtitle, image_path, bullets, image_pos, note=None):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, title, subtitle)

    add_bullet_box(
        slide,
        Inches(0.55),
        Inches(1.35),
        Inches(4.0),
        Inches(4.9),
        "答辩讲述要点",
        bullets,
    )

    add_image_with_frame(
        slide,
        image_path,
        Inches(image_pos["x"]),
        Inches(image_pos["y"]),
        w=Inches(image_pos["w"]) if "w" in image_pos else None,
        h=Inches(image_pos["h"]) if "h" in image_pos else None,
    )

    if note:
        add_note(slide, Inches(0.65), Inches(6.35), Inches(12.0), Inches(0.48), note)

    add_footer(slide)


def main():
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)

    build_slide(
        prs,
        "控制软件总体架构",
        "基于分层设计组织控制、采样、驱动与调试模块",
        IMG_DIR / "控制软件总体架构.png",
        [
            "软件整体划分为底层驱动层、数据采集层、控制算法层和通信与调试层。",
            "TIM1 与 ADC 构成实时控制节拍，主循环负责通信、波形与日志服务。",
            "模块边界清晰，便于答辩时说明“软件如何支撑 FOC 闭环调速”。",
        ],
        {"x": 4.9, "y": 1.35, "w": 7.85, "h": 4.65},
        "这一页先讲清“分层架构”，后面的电流环、速度环和上位机功能都可顺着这张图展开。",
    )

    build_slide(
        prs,
        "电流环控制软件实现",
        "ADC 中断内完成电流反馈、PI 调节、SVPWM 与 PWM 刷新",
        IMG_DIR / "电流环.png",
        [
            "电流环由 Current_Sensor、FOC、Current_Loop、PID 和 PWM 模块协同完成。",
            "软件根据相电流与电角度计算 id、iq，再通过 d/q 双 PI 输出 vd、vq。",
            "PI 输出经反 Park、SVPWM、死区补偿后刷新 PWM，实现快速内环控制。",
        ],
        {"x": 4.95, "y": 1.45, "w": 7.85, "h": 4.35},
        "答辩时可强调：电流环是实时性最强的部分，关键运算都放在 ADC 采样中断内执行。",
    )

    build_slide(
        prs,
        "速度环控制结构",
        "速度外环根据转速偏差生成 iq_ref，并通过电流环执行",
        IMG_DIR / "速度环.png",
        [
            "目标速度与实际速度比较后进入速度 PI，输出转矩电流参考值 iq_ref。",
            "TLE5012B / GMR 角度传感器提供速度反馈，电流环负责快速跟踪电流给定。",
            "双闭环结构兼顾动态响应和稳态精度，是本系统调速的核心控制形式。",
        ],
        {"x": 4.95, "y": 1.55, "w": 7.7, "h": 3.9},
        "这一页更偏“控制关系”，重点说明速度环不直接控 PWM，而是通过 iq_ref 驱动电流环。",
    )

    build_slide(
        prs,
        "速度环软件实现与在线整定",
        "速度目标、斜坡、PI 输出与 TuneControl 在线调参共同形成外环控制逻辑",
        IMG_DIR / "速度环控制软件结构图.png",
        [
            "软件同时维护 target_rpm_cmd 与 target_rpm，加入加速度斜坡限制，避免速度突变。",
            "速度 PI 输出的 iq_target 还会经过限幅处理，再送入 Current_Loop 作为 q 轴给定。",
            "TuneControl 支持在线修改 Kp、Ki、Kd、目标转速、加速度与电流限幅参数。",
        ],
        {"x": 5.75, "y": 1.38, "w": 6.4, "h": 5.15},
        "如果老师问为什么要做上位机调参，这一页可以直接说明：速度环参数是实验整定的重点。",
    )

    build_slide(
        prs,
        "通信与调试功能",
        "CDCTL、TuneControl、WaveTrace 与 Debug 构成实验调试支撑链路",
        IMG_DIR / "通信与调试功能示意图.png",
        [
            "CDCTL 作为底层通信枢纽，连接上位机与 TuneControl、WaveTrace、Debug 模块。",
            "WaveTrace 输出 ia/ib/ic、id/iq、va/vb/vc、speed 等关键变量，用于波形观测。",
            "TuneControl 支持在线读写速度环参数；Debug 输出启动日志和故障信息，便于联调定位。",
        ],
        {"x": 5.15, "y": 1.45, "w": 7.3, "h": 4.85},
        "实际使用中，调参前先停止波形流更稳；这一点能体现你对系统工程细节的理解。",
    )

    prs.save(str(OUT_PATH))
    print(OUT_PATH)


if __name__ == "__main__":
    main()
