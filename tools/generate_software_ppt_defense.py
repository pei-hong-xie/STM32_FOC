from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_CONNECTOR, MSO_SHAPE
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
IMG_DIR = ROOT / "FILE" / "答辩PPT" / "图片" / "软件部分"
OUT_PATH = ROOT / "FILE" / "答辩PPT" / "软件部分_答辩版_5页.pptx"

BG = RGBColor(247, 247, 243)
TITLE = RGBColor(20, 42, 36)
ACCENT = RGBColor(41, 103, 86)
ACCENT_SOFT = RGBColor(224, 238, 233)
TEXT = RGBColor(54, 66, 61)
MUTED = RGBColor(98, 112, 108)
WHITE = RGBColor(255, 255, 255)
LINE = RGBColor(192, 206, 201)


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
    tb = slide.shapes.add_textbox(Inches(0.48), Inches(0.28), Inches(8.5), Inches(0.45))
    p = tb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(25)
    r.font.bold = True
    r.font.color.rgb = TITLE

    sb = slide.shapes.add_textbox(Inches(0.5), Inches(0.78), Inches(10.5), Inches(0.25))
    p = sb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = subtitle
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(11)
    r.font.color.rgb = MUTED


def add_footer(slide, page_idx):
    tb = slide.shapes.add_textbox(Inches(11.1), Inches(7.0), Inches(1.8), Inches(0.2))
    p = tb.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.RIGHT
    r = p.add_run()
    r.text = f"软件部分 · 第 {page_idx} 页"
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(9)
    r.font.color.rgb = MUTED


def add_bullet_panel(slide, x, y, w, h, header, bullets):
    panel = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    panel.fill.solid()
    panel.fill.fore_color.rgb = WHITE
    panel.line.color.rgb = LINE
    panel.line.width = Pt(1.0)

    tf = panel.text_frame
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

    for item in bullets:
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
    r.font.bold = True
    r.font.size = Pt(12.5)
    r.font.color.rgb = TITLE


def add_image_frame(slide, path, x, y, w, h):
    frame = slide.shapes.add_shape(
        MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE,
        x - Inches(0.05),
        y - Inches(0.05),
        w + Inches(0.10),
        h + Inches(0.10),
    )
    frame.fill.solid()
    frame.fill.fore_color.rgb = WHITE
    frame.line.color.rgb = LINE
    frame.line.width = Pt(1.0)
    slide.shapes.add_picture(str(path), x, y, width=w, height=h)


def add_subtitle(slide, x, y, w, text):
    tb = slide.shapes.add_textbox(x, y, w, Inches(0.28))
    p = tb.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.name = "Microsoft YaHei"
    r.font.bold = True
    r.font.size = Pt(13)
    r.font.color.rgb = ACCENT


def add_flow_box(slide, x, y, w, h, text, fill=WHITE):
    shape = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    shape.fill.solid()
    shape.fill.fore_color.rgb = fill
    shape.line.color.rgb = LINE
    shape.line.width = Pt(1.0)
    tf = shape.text_frame
    tf.clear()
    tf.word_wrap = True
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(12)
    r.font.bold = True
    r.font.color.rgb = TITLE
    return shape


def connect_down(slide, upper, lower):
    x1 = upper.left + upper.width / 2
    y1 = upper.top + upper.height
    x2 = lower.left + lower.width / 2
    y2 = lower.top
    line = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, x1, y1, x2, y2)
    line.line.color.rgb = ACCENT
    line.line.width = Pt(1.4)
    line.line.end_arrowhead = True


def connect_right(slide, left, right):
    x1 = left.left + left.width
    y1 = left.top + left.height / 2
    x2 = right.left
    y2 = right.top + right.height / 2
    line = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, x1, y1, x2, y2)
    line.line.color.rgb = ACCENT
    line.line.width = Pt(1.4)
    line.line.end_arrowhead = True


def build_slide_1(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "控制软件总体架构", "先总后分：用一页建立老师对软件层次和控制主链路的整体地图")
    add_bullet_panel(
        slide,
        Inches(0.55), Inches(1.30), Inches(4.0), Inches(4.95),
        "本页只讲三件事",
        [
            "软件分为底层驱动层、数据采集层、控制算法层和通信与调试层。",
            "主控制链路是“采样 → 计算 → PWM 输出”，通信模块不参与实时控制主链路。",
            "TIM1 + ADC 提供节拍，Current_Sensor + TLE5012B 提供反馈，Current_Loop + Speed_Loop 完成双闭环。",
        ],
    )
    add_image_frame(slide, IMG_DIR / "控制软件总体架构.png", Inches(4.9), Inches(1.35), Inches(7.85), Inches(4.55))
    add_note(slide, Inches(0.7), Inches(6.30), Inches(12.0), Inches(0.48), "讲述顺序建议：平台 → 分层 → 主链路 → 工程价值，不展开具体协议和参数。")
    add_footer(slide, 1)


def build_slide_2(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "软件运行机制", "突出“中断负责核心控制，主循环负责辅助服务”这一实时性设计")

    add_bullet_panel(
        slide,
        Inches(0.50), Inches(1.22), Inches(3.35), Inches(5.45),
        "本页讲述重点",
        [
            "上电后依次完成外设、驱动、传感器、PWM 和电流环初始化，并完成零点与角度标定。",
            "TIM1 触发 ADC 注入采样，ADC 中断内执行电流采样、角度更新、PI 调节、SVPWM 和 PWM 更新。",
            "主循环仅运行 CDCTL_Routine、TuneControl_Service 和 WaveTrace_Service。",
        ],
    )

    add_subtitle(slide, Inches(4.15), Inches(1.18), Inches(3.9), "系统初始化流程")
    init1 = add_flow_box(slide, Inches(4.28), Inches(1.55), Inches(3.55), Inches(0.48), "HAL库与系统时钟初始化")
    init2 = add_flow_box(slide, Inches(4.28), Inches(2.18), Inches(3.55), Inches(0.54), "外设初始化\nGPIO / DMA / TIM / SPI / ADC / UART")
    init3 = add_flow_box(slide, Inches(4.28), Inches(2.90), Inches(3.55), Inches(0.54), "驱动器与传感器初始化\nDRV8323RS / Current_Sensor / TLE5012B")
    init4 = add_flow_box(slide, Inches(4.28), Inches(3.62), Inches(3.55), Inches(0.48), "PWM启动与 CurrentLoop_Init")
    init5 = add_flow_box(slide, Inches(4.28), Inches(4.28), Inches(3.55), Inches(0.54), "电流零点与角度标定\n装载默认运行模式")
    for a, b in [(init1, init2), (init2, init3), (init3, init4), (init4, init5)]:
        connect_down(slide, a, b)

    add_subtitle(slide, Inches(8.35), Inches(1.18), Inches(4.15), "实时控制流程")
    rt1 = add_flow_box(slide, Inches(8.55), Inches(1.55), Inches(3.75), Inches(0.48), "TIM1触发 ADC 注入采样")
    rt2 = add_flow_box(slide, Inches(8.55), Inches(2.18), Inches(3.75), Inches(0.54), "ADC中断进入\nCurrent_Sensor_AdcIsr()")
    rt3 = add_flow_box(slide, Inches(8.55), Inches(2.90), Inches(3.75), Inches(0.54), "电流采样与角度更新\n三相电流重构，计算 id / iq")
    rt4 = add_flow_box(slide, Inches(8.55), Inches(3.62), Inches(3.75), Inches(0.54), "CurrentLoop_Step()\n速度环更新 + d/q PI 调节")
    rt5 = add_flow_box(slide, Inches(8.55), Inches(4.34), Inches(3.75), Inches(0.54), "InvPark + SVPWM + 死区补偿\n刷新 PWM 占空比并推送波形数据")
    for a, b in [(rt1, rt2), (rt2, rt3), (rt3, rt4), (rt4, rt5)]:
        connect_down(slide, a, b)

    add_note(slide, Inches(4.15), Inches(5.85), Inches(8.15), Inches(0.72), "工程事实：入口在 main.c；核心调用链为 ADC1_2_IRQHandler → Current_Sensor_AdcIsr() → CurrentLoop_Step()。")
    add_footer(slide, 2)


def build_slide_3(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "电流环控制软件实现", "强调快速内环如何在代码中落地，而不是重复理论公式推导")
    add_bullet_panel(
        slide,
        Inches(0.55), Inches(1.30), Inches(4.0), Inches(4.95),
        "本页讲述重点",
        [
            "电流环在 ADC 中断中执行，是实时性要求最高的控制部分。",
            "先完成两相采样与三相电流重构，再结合电角度得到 id、iq 反馈量。",
            "Current_Loop 中对 d / q 轴分别进行 PI 调节，随后经过 InvPark、SVPWM、死区补偿更新 PWM。",
        ],
    )
    add_image_frame(slide, IMG_DIR / "电流环.png", Inches(4.95), Inches(1.45), Inches(7.75), Inches(4.35))
    add_note(slide, Inches(0.7), Inches(6.28), Inches(12.0), Inches(0.52), "工程亮点可顺手点出：两电阻采样重构、母线电压补偿、死区补偿、ADC 采样组合动态切换。")
    add_footer(slide, 3)


def build_slide_4(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "速度环控制软件实现", "说明速度外环如何生成 iq_ref，并与电流环形成快慢双闭环")
    add_bullet_panel(
        slide,
        Inches(0.55), Inches(1.28), Inches(4.0), Inches(4.95),
        "本页讲述重点",
        [
            "速度环读取 TLE5012B 计算得到的机械转速反馈，不直接控制 PWM。",
            "软件同时维护 target_rpm_cmd 与 target_rpm，通过斜坡限制避免目标速度突变。",
            "速度 PI 输出 iq_target，再送入 Current_Loop 作为 q 轴电流给定，体现“外环慢、内环快”。",
        ],
    )
    add_image_frame(slide, IMG_DIR / "速度环控制软件结构图.png", Inches(5.25), Inches(1.35), Inches(3.0), Inches(4.95))
    add_image_frame(slide, IMG_DIR / "速度环.png", Inches(8.55), Inches(2.10), Inches(4.1), Inches(2.95))
    add_note(slide, Inches(0.7), Inches(6.28), Inches(12.0), Inches(0.52), "答辩时可补一句：速度环默认参数来自 Speed_Loop，启动时又会被 Current_Loop 的整机默认配置统一设置。")
    add_footer(slide, 4)


def build_slide_5(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "通信调试与工程化能力", "让老师看到系统不仅能运行，还具备在线整定、波形观测与日志定位能力")
    add_bullet_panel(
        slide,
        Inches(0.55), Inches(1.28), Inches(4.0), Inches(4.95),
        "本页讲述重点",
        [
            "CDCTL 作为底层通信枢纽，连接上位机与 TuneControl、WaveTrace、Debug 模块。",
            "TuneControl 支持在线读写速度环参数、目标速度、加速度和电流限幅。",
            "WaveTrace 支持上传 ia / ib / ic、id / iq、va / vb / vc、速度和角度等关键变量，Debug 输出启动日志与故障信息。",
        ],
    )
    add_image_frame(slide, IMG_DIR / "通信与调试功能示意图.png", Inches(5.10), Inches(1.45), Inches(7.35), Inches(4.85))
    add_note(slide, Inches(0.7), Inches(6.28), Inches(12.0), Inches(0.52), "收束方式建议：本系统的软件不只是算法移植，而是一套可调、可观测、可验证的控制实现平台。")
    add_footer(slide, 5)


def main():
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)

    build_slide_1(prs)
    build_slide_2(prs)
    build_slide_3(prs)
    build_slide_4(prs)
    build_slide_5(prs)

    prs.save(str(OUT_PATH))
    print(OUT_PATH)


if __name__ == "__main__":
    main()
