from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_CONNECTOR
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
IMG_DIR = ROOT / "FILE" / "答辩PPT" / "图片" / "软件部分"
OUT_PATH = ROOT / "FILE" / "答辩PPT" / "软件部分_纯重制版_5页.pptx"

BLACK = RGBColor(28, 28, 28)
GRAY = RGBColor(98, 98, 98)
LIGHT = RGBColor(244, 246, 248)
MID = RGBColor(218, 224, 230)
BLUE = RGBColor(46, 91, 170)
BLUE_LIGHT = RGBColor(231, 239, 252)
ORANGE = RGBColor(215, 120, 20)
ORANGE_LIGHT = RGBColor(255, 241, 224)
GREEN = RGBColor(34, 126, 92)
GREEN_LIGHT = RGBColor(228, 244, 238)
WHITE = RGBColor(255, 255, 255)


def base_slide(prs, title, subtitle, tag):
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    slide.background.fill.solid()
    slide.background.fill.fore_color.rgb = WHITE

    tag_box = slide.shapes.add_shape(
        MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE,
        Inches(0.45), Inches(0.35), Inches(1.5), Inches(0.42)
    )
    tag_box.fill.solid()
    tag_box.fill.fore_color.rgb = BLUE_LIGHT
    tag_box.line.color.rgb = BLUE_LIGHT
    tf = tag_box.text_frame
    tf.clear()
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = tag
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(11)
    r.font.bold = True
    r.font.color.rgb = BLUE

    title_box = slide.shapes.add_textbox(Inches(0.45), Inches(0.92), Inches(7.6), Inches(0.45))
    p = title_box.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(24)
    r.font.bold = True
    r.font.color.rgb = BLACK

    sub_box = slide.shapes.add_textbox(Inches(0.47), Inches(1.34), Inches(9.8), Inches(0.28))
    p = sub_box.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = subtitle
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(10.5)
    r.font.color.rgb = GRAY

    line = slide.shapes.add_shape(
        MSO_AUTO_SHAPE_TYPE.RECTANGLE,
        Inches(0.45), Inches(1.74), Inches(12.1), Inches(0.03)
    )
    line.fill.solid()
    line.fill.fore_color.rgb = MID
    line.line.fill.background()
    return slide


def text_card(slide, x, y, w, h, title, bullets, fill=LIGHT, accent=BLUE):
    box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    box.fill.solid()
    box.fill.fore_color.rgb = fill
    box.line.color.rgb = fill
    tf = box.text_frame
    tf.clear()
    tf.word_wrap = True
    tf.margin_left = Pt(10)
    tf.margin_right = Pt(10)
    tf.margin_top = Pt(8)
    tf.margin_bottom = Pt(8)

    p = tf.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(15)
    r.font.bold = True
    r.font.color.rgb = accent
    p.space_after = Pt(7)

    for item in bullets:
        p = tf.add_paragraph()
        p.text = item
        p.bullet = True
        p.level = 0
        p.space_after = Pt(6)
        p.font.name = "Microsoft YaHei"
        p.font.size = Pt(13.2)
        p.font.color.rgb = BLACK
    return box


def image_box(slide, path, x, y, w, h):
    frame = slide.shapes.add_shape(
        MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE,
        x - Inches(0.03), y - Inches(0.03), w + Inches(0.06), h + Inches(0.06)
    )
    frame.fill.solid()
    frame.fill.fore_color.rgb = WHITE
    frame.line.color.rgb = MID
    frame.line.width = Pt(1.0)
    slide.shapes.add_picture(str(path), x, y, width=w, height=h)


def pill(slide, x, y, w, h, text, fill, color):
    s = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    s.fill.solid()
    s.fill.fore_color.rgb = fill
    s.line.color.rgb = fill
    tf = s.text_frame
    tf.clear()
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(12)
    r.font.bold = True
    r.font.color.rgb = color
    return s


def step_box(slide, x, y, w, h, text, idx):
    box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    box.fill.solid()
    box.fill.fore_color.rgb = WHITE
    box.line.color.rgb = MID
    box.line.width = Pt(1.0)

    circ = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.OVAL, x + Inches(0.08), y + Inches(0.12), Inches(0.32), Inches(0.32))
    circ.fill.solid()
    circ.fill.fore_color.rgb = BLUE
    circ.line.color.rgb = BLUE
    tf = circ.text_frame
    tf.clear()
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = str(idx)
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(11)
    r.font.bold = True
    r.font.color.rgb = WHITE

    tb = slide.shapes.add_textbox(x + Inches(0.5), y + Inches(0.08), w - Inches(0.62), h - Inches(0.16))
    tb.text_frame.word_wrap = True
    tb.text_frame.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = text
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(12.5)
    r.font.bold = True
    r.font.color.rgb = BLACK
    return box


def arrow_right(slide, left, right):
    x1 = left.left + left.width
    y1 = left.top + left.height / 2
    x2 = right.left
    y2 = right.top + right.height / 2
    c = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, x1, y1, x2, y2)
    c.line.color.rgb = ORANGE
    c.line.width = Pt(1.5)
    c.line.end_arrowhead = True


def arrow_down(slide, top, bottom):
    x1 = top.left + top.width / 2
    y1 = top.top + top.height
    x2 = bottom.left + bottom.width / 2
    y2 = bottom.top
    c = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, x1, y1, x2, y2)
    c.line.color.rgb = ORANGE
    c.line.width = Pt(1.5)
    c.line.end_arrowhead = True


def slide1(prs):
    slide = base_slide(
        prs,
        "软件部分总览：先讲 MCU 资源，再讲控制链路",
        "这一版不沿用前面的模板，直接围绕片上资源使用来组织软件章节",
        "Page 01"
    )
    text_card(
        slide, Inches(0.5), Inches(2.0), Inches(4.1), Inches(3.4),
        "本页讲述框架",
        [
            "TIM1、ADC1/ADC2、SPI1、SPI2、DMA 和 EXTI 共同支撑控制软件运行。",
            "控制主链路由 TIM1 触发 ADC 采样，再由 ADC1_2 中断驱动 FOC 双闭环计算。",
            "通信调试链路由 SPI2 + DMA2 + EXTI 承接，上位机整定与波形观测在主循环中服务。",
        ],
        fill=LIGHT,
        accent=BLUE,
    )
    image_box(slide, IMG_DIR / "控制软件总体架构.png", Inches(4.95), Inches(2.0), Inches(7.4), Inches(3.5))
    pill(slide, Inches(0.6), Inches(5.8), Inches(2.45), Inches(0.42), "TIM1 + ADC1/2：实时控制", BLUE_LIGHT, BLUE)
    pill(slide, Inches(3.3), Inches(5.8), Inches(2.0), Inches(0.42), "SPI1：角度反馈", GREEN_LIGHT, GREEN)
    pill(slide, Inches(5.55), Inches(5.8), Inches(3.15), Inches(0.42), "SPI2 + DMA + EXTI：上位机通信", ORANGE_LIGHT, ORANGE)
    pill(slide, Inches(8.95), Inches(5.8), Inches(2.7), Inches(0.42), "主循环：Tune / Trace / Log", BLUE_LIGHT, BLUE)


def slide2(prs):
    slide = base_slide(
        prs,
        "关键中断与触发关系",
        "用一页把“谁触发谁、在哪个中断里做什么”讲清楚",
        "Page 02"
    )
    left = text_card(
        slide, Inches(0.5), Inches(2.0), Inches(3.7), Inches(3.8),
        "关键硬件配置",
        [
            "TIM1：中心对齐 PWM，Period=4095，同时把 TRGO2 配为 OC5REF。",
            "ADC1/ADC2：注入通道由 TIM1_TRGO2 下降沿触发，同步采样相电流。",
            "Current_Sensor_Init 中使能 ADC1_2_IRQn，作为控制核心中断入口。",
        ],
        fill=LIGHT,
        accent=ORANGE,
    )
    b1 = step_box(slide, Inches(4.55), Inches(2.05), Inches(1.7), Inches(0.72), "TIM1\n中心对齐 PWM", 1)
    b2 = step_box(slide, Inches(6.55), Inches(2.05), Inches(1.55), Inches(0.72), "TRGO2\nOC5REF", 2)
    b3 = step_box(slide, Inches(8.35), Inches(2.05), Inches(1.95), Inches(0.72), "ADC1/ADC2\n注入采样", 3)
    b4 = step_box(slide, Inches(10.55), Inches(2.05), Inches(1.75), Inches(0.72), "ADC1_2_IRQn\n中断进入", 4)
    arrow_right(slide, b1, b2)
    arrow_right(slide, b2, b3)
    arrow_right(slide, b3, b4)

    b5 = step_box(slide, Inches(5.3), Inches(3.45), Inches(2.15), Inches(0.72), "读取 adc1/adc2\n更新母线电压", 5)
    b6 = step_box(slide, Inches(7.75), Inches(3.45), Inches(2.2), Inches(0.72), "读取角度\n计算机械角/电角度", 6)
    b7 = step_box(slide, Inches(10.25), Inches(3.45), Inches(2.05), Inches(0.72), "CurrentLoop_Step\n执行双闭环", 7)
    arrow_right(slide, b5, b6)
    arrow_right(slide, b6, b7)
    arrow_down(slide, b4, b6)
    add_note(slide, Inches(0.55), Inches(6.1), Inches(11.8), Inches(0.45), "答辩可直接说：TIM1 建立控制时间基准，ADC 中断承接采样和运算，所以实时性是由片上资源协同保证的。")


def slide3(prs):
    slide = base_slide(
        prs,
        "ADC1_2 中断里完成的控制任务",
        "这一页不重复公式，重点说明中断内部任务拆分和资源调用关系",
        "Page 03"
    )
    text_card(
        slide, Inches(0.5), Inches(2.0), Inches(3.9), Inches(3.9),
        "中断内部四个动作",
        [
            "动作 1：从 ADC1/ADC2 注入寄存器中取样，得到两路相电流原始值。",
            "动作 2：通过 SPI1 读取 TLE5012B 角度，更新转速、机械角和电角度。",
            "动作 3：完成两电阻采样重构，再做 Clarke/Park 计算得到 id、iq。",
            "动作 4：CurrentLoop_Step 中执行速度环、d/q 轴 PI、InvPark、SVPWM 和 PWM 更新。",
        ],
        fill=LIGHT,
        accent=GREEN,
    )
    image_box(slide, IMG_DIR / "电流环.png", Inches(4.8), Inches(2.0), Inches(7.5), Inches(3.95))
    pill(slide, Inches(4.95), Inches(6.15), Inches(2.2), Inches(0.38), "两电阻采样重构", ORANGE_LIGHT, ORANGE)
    pill(slide, Inches(7.3), Inches(6.15), Inches(1.85), Inches(0.38), "母线电压补偿", GREEN_LIGHT, GREEN)
    pill(slide, Inches(9.3), Inches(6.15), Inches(1.75), Inches(0.38), "死区补偿", BLUE_LIGHT, BLUE)
    pill(slide, Inches(11.2), Inches(6.15), Inches(1.05), Inches(0.38), "PWM更新", ORANGE_LIGHT, ORANGE)


def slide4(prs):
    slide = base_slide(
        prs,
        "通信与调试链路占用了哪些 MCU 资源",
        "把控制主链路和通信调试链路分开讲，结构会更清晰",
        "Page 04"
    )
    text_card(
        slide, Inches(0.5), Inches(2.0), Inches(3.85), Inches(3.95),
        "通信调试链路",
        [
            "SPI2 作为 CDCTL 的底层物理接口。",
            "EXTI9_5_IRQHandler 负责响应通信芯片中断引脚。",
            "DMA2_Channel1_IRQHandler 负责承接 SPI2 DMA 接收完成。",
            "主循环中再执行 CDCTL_Routine、TuneControl_Service 和 WaveTrace_Service。",
        ],
        fill=LIGHT,
        accent=ORANGE,
    )
    image_box(slide, IMG_DIR / "通信与调试功能示意图.png", Inches(4.8), Inches(2.0), Inches(7.5), Inches(3.9))
    pill(slide, Inches(4.95), Inches(6.15), Inches(1.8), Inches(0.38), "SPI2", ORANGE_LIGHT, ORANGE)
    pill(slide, Inches(6.95), Inches(6.15), Inches(2.15), Inches(0.38), "EXTI9_5_IRQn", BLUE_LIGHT, BLUE)
    pill(slide, Inches(9.35), Inches(6.15), Inches(2.45), Inches(0.38), "DMA2_Channel1_IRQn", GREEN_LIGHT, GREEN)


def slide5(prs):
    slide = base_slide(
        prs,
        "收束：软件部分该怎样答辩",
        "把老师最关心的“资源使用、控制实时性、工程化能力”三件事收在一起",
        "Page 05"
    )
    text_card(
        slide, Inches(0.5), Inches(2.0), Inches(3.95), Inches(4.1),
        "建议的结束句法",
        [
            "第一句：本系统的软件不是简单地写了几个控制环，而是围绕 STM32 片上资源做了明确分工。",
            "第二句：TIM1 与 ADC 中断负责实时控制主链路，SPI2 + DMA + EXTI 负责通信调试链路。",
            "第三句：最终实现了可运行、可调试、可观测的完整 FOC 控制平台。",
        ],
        fill=LIGHT,
        accent=BLUE,
    )
    image_box(slide, IMG_DIR / "速度环控制软件结构图.png", Inches(4.95), Inches(2.05), Inches(2.75), Inches(3.6))
    image_box(slide, IMG_DIR / "速度环.png", Inches(8.0), Inches(2.55), Inches(4.0), Inches(2.55))
    pill(slide, Inches(4.95), Inches(6.05), Inches(2.05), Inches(0.42), "外环慢、内环快", BLUE_LIGHT, BLUE)
    pill(slide, Inches(7.25), Inches(6.05), Inches(2.15), Inches(0.42), "目标速度斜坡处理", GREEN_LIGHT, GREEN)
    pill(slide, Inches(9.65), Inches(6.05), Inches(2.1), Inches(0.42), "在线调参和波形观测", ORANGE_LIGHT, ORANGE)


def add_note(slide, x, y, w, h, text):
    box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    box.fill.solid()
    box.fill.fore_color.rgb = LIGHT
    box.line.color.rgb = MID
    box.line.width = Pt(1.0)
    tf = box.text_frame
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
    r.font.color.rgb = BLACK


def main():
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)

    slide1(prs)
    slide2(prs)
    slide3(prs)
    slide4(prs)
    slide5(prs)

    prs.save(str(OUT_PATH))
    print(OUT_PATH)


if __name__ == "__main__":
    main()
