from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_CONNECTOR, MSO_SHAPE
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
IMG_DIR = ROOT / "FILE" / "答辩PPT" / "图片" / "软件部分"
OUT_PATH = ROOT / "FILE" / "答辩PPT" / "软件部分_资源与中断版_5页.pptx"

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
    tb = slide.shapes.add_textbox(Inches(0.48), Inches(0.28), Inches(8.8), Inches(0.45))
    p = tb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(25)
    r.font.bold = True
    r.font.color.rgb = TITLE

    sb = slide.shapes.add_textbox(Inches(0.5), Inches(0.78), Inches(11.2), Inches(0.25))
    p = sb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = subtitle
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(11)
    r.font.color.rgb = MUTED


def add_footer(slide, page_idx):
    tb = slide.shapes.add_textbox(Inches(10.9), Inches(7.0), Inches(2.0), Inches(0.2))
    p = tb.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.RIGHT
    r = p.add_run()
    r.text = f"软件部分 · 资源与中断视角 · 第 {page_idx} 页"
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(8.8)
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
    r.font.size = Pt(12.2)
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


def add_box(slide, x, y, w, h, text, fill=WHITE, font_size=12, bold=True):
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
    r.font.size = Pt(font_size)
    r.font.bold = bold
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
    add_title(slide, "MCU 资源视角下的软件总体架构", "先说明用了哪些片上资源，再说明这些资源如何支撑控制、采样、通信与调试")
    add_bullet_panel(
        slide,
        Inches(0.55), Inches(1.32), Inches(4.0), Inches(4.95),
        "本页讲述重点",
        [
            "TIM1 提供三相 PWM 输出，同时通过 TRGO2 触发 ADC1/2 注入采样，形成实时控制节拍。",
            "ADC1/ADC2 负责相电流与母线电压采样，SPI1 负责 TLE5012B 角度读取，SPI2 + DMA + EXTI 负责 CDCTL 通信。",
            "软件结构虽然分层，但底层真正的核心是 MCU 资源调度：中断链路负责实时控制，主循环负责辅助服务。",
        ],
    )
    add_image_frame(slide, IMG_DIR / "控制软件总体架构.png", Inches(4.92), Inches(1.38), Inches(7.82), Inches(4.55))
    add_note(slide, Inches(0.7), Inches(6.30), Inches(12.0), Inches(0.50), "开场就把“软件分层”与“MCU 资源分工”绑定起来，老师更容易理解你的实现不是纸面算法。")
    add_footer(slide, 1)


def build_slide_2(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "实时控制主链路：TIM1 → ADC1/2 → ADC1_2_IRQn", "这一页突出最关键的中断触发关系，说明控制软件的实时性从哪里来")
    add_bullet_panel(
        slide,
        Inches(0.52), Inches(1.30), Inches(3.55), Inches(5.05),
        "本页讲述重点",
        [
            "TIM1 采用中心对齐 PWM，自动重装值为 4095；同时将 TRGO2 配置为 OC5REF，用作 ADC 注入采样触发源。",
            "ADC1/ADC2 的注入通道由 TIM1_TRGO2 下降沿触发，实现固定节拍的同步电流采样。",
            "Current_Sensor_Init 中开启 ADC1_2_IRQn，优先级为 (1,0)，由该中断驱动整个电流环和速度环计算。",
        ],
    )

    add_subtitle(slide, Inches(4.35), Inches(1.20), Inches(8.1), "硬件触发到控制执行的核心链路")
    b1 = add_box(slide, Inches(4.55), Inches(1.65), Inches(1.55), Inches(0.58), "TIM1\n中心对齐PWM", fill=ACCENT_SOFT)
    b2 = add_box(slide, Inches(6.35), Inches(1.65), Inches(1.60), Inches(0.58), "TRGO2\nOC5REF", fill=ACCENT_SOFT)
    b3 = add_box(slide, Inches(8.20), Inches(1.65), Inches(1.95), Inches(0.58), "ADC1 / ADC2\n注入通道采样", fill=ACCENT_SOFT)
    b4 = add_box(slide, Inches(10.40), Inches(1.65), Inches(1.95), Inches(0.58), "ADC1_2_IRQn\n中断进入", fill=ACCENT_SOFT)
    for a, b in [(b1, b2), (b2, b3), (b3, b4)]:
        connect_right(slide, a, b)

    c1 = add_box(slide, Inches(5.05), Inches(2.95), Inches(2.20), Inches(0.62), "读取 ADC1/2 注入值\n更新母线电压")
    c2 = add_box(slide, Inches(7.55), Inches(2.95), Inches(2.20), Inches(0.62), "SPI1 读取编码器角度\n更新机械角 / 电角度")
    c3 = add_box(slide, Inches(10.05), Inches(2.95), Inches(2.10), Inches(0.62), "Current_Sensor_CurrentLoopStep\n重构 ia/ib/ic 与 id/iq")
    for a, b in [(c1, c2), (c2, c3)]:
        connect_right(slide, a, b)

    d1 = add_box(slide, Inches(5.05), Inches(4.10), Inches(2.20), Inches(0.62), "SpeedLoop_Step\n更新 iq_target")
    d2 = add_box(slide, Inches(7.55), Inches(4.10), Inches(2.20), Inches(0.62), "d / q 轴 PI 调节\n输出 vd / vq")
    d3 = add_box(slide, Inches(10.05), Inches(4.10), Inches(2.10), Inches(0.62), "InvPark + SVPWM\n刷新 PWM 比较值")
    for a, b in [(d1, d2), (d2, d3)]:
        connect_right(slide, a, b)

    connect_down(slide, b4, c2)
    connect_down(slide, c2, d2)
    add_note(slide, Inches(4.35), Inches(5.45), Inches(8.0), Inches(0.86), "一句话总结本页：用 TIM1 建立控制节拍，用 ADC 中断承接采样和运算，所以“中断负责核心控制”不是概念，而是代码中的真实实现。")
    add_footer(slide, 2)


def build_slide_3(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "ADC1_2 中断内部做了什么", "从中断服务程序视角解释电流环与速度环的具体软件工作内容")
    add_bullet_panel(
        slide,
        Inches(0.55), Inches(1.30), Inches(4.0), Inches(4.95),
        "本页讲述重点",
        [
            "在 Current_Sensor_AdcIsr 中先读取注入采样值，再更新母线电压和编码器角度。",
            "之后完成三相电流重构与 Clarke/Park 变换，得到 id、iq 反馈量。",
            "CurrentLoop_Step 中再执行速度环、d/q 轴 PI、InvPark、SVPWM、死区补偿和 PWM 更新。",
        ],
    )
    add_image_frame(slide, IMG_DIR / "电流环.png", Inches(4.95), Inches(1.40), Inches(7.80), Inches(4.35))
    add_note(slide, Inches(0.7), Inches(6.28), Inches(12.0), Inches(0.52), "答辩时可点出：电流环不仅是算法实现，还结合了两电阻采样重构、母线电压补偿和 ADC 采样组合切换。")
    add_footer(slide, 3)


def build_slide_4(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "通信与调试链路：EXTI9_5 与 DMA2_Channel1", "除了控制主链路外，软件还使用外部中断和 DMA 中断支撑上位机通信")
    add_bullet_panel(
        slide,
        Inches(0.55), Inches(1.26), Inches(4.0), Inches(5.02),
        "本页讲述重点",
        [
            "APP_ENABLE_COMM 打开后，在 main.c 中额外使能 EXTI9_5_IRQn 和 DMA2_Channel1_IRQn。",
            "EXTI9_5_IRQHandler 调用 CDCTL_EXTI_IRQHandler，用于响应通信芯片的中断引脚事件。",
            "DMA2_Channel1_IRQHandler 调用 CDCTL_DMA_RX_IRQHandler，承接 SPI2 的 DMA 接收完成处理。",
        ],
    )
    add_image_frame(slide, IMG_DIR / "通信与调试功能示意图.png", Inches(5.05), Inches(1.38), Inches(7.35), Inches(4.75))
    add_note(slide, Inches(5.05), Inches(6.22), Inches(7.35), Inches(0.55), "主循环中的 CDCTL_Routine、TuneControl_Service、WaveTrace_Service 与这两类中断配合，构成上位机调参与波形传输链路。")
    add_footer(slide, 4)


def build_slide_5(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "MCU 资源使用总结与工程意义", "最后回到“为什么这样分配 MCU 资源”这一工程问题")
    add_bullet_panel(
        slide,
        Inches(0.55), Inches(1.28), Inches(4.05), Inches(4.95),
        "资源使用总结",
        [
            "TIM1：三相 PWM 输出 + TRGO2 触发 ADC，构成控制时间基准。",
            "ADC1 / ADC2：注入采样相电流，常规通道低频更新母线电压。",
            "SPI1：读取 TLE5012B 角度；当前版本采用阻塞式读取，DMA 采样方案已预留但未启用。",
            "SPI2 + DMA2 + EXTI：服务 CDCTL 上位机通信；主循环负责参数整定、波形上传与日志服务。",
        ],
    )

    add_subtitle(slide, Inches(4.95), Inches(1.30), Inches(7.25), "答辩收束方式")
    q1 = add_box(slide, Inches(5.20), Inches(1.80), Inches(2.05), Inches(0.62), "实时控制链路\n由中断承载", fill=ACCENT_SOFT)
    q2 = add_box(slide, Inches(7.55), Inches(1.80), Inches(2.05), Inches(0.62), "辅助通信链路\n由 DMA / EXTI 承载", fill=ACCENT_SOFT)
    q3 = add_box(slide, Inches(9.90), Inches(1.80), Inches(2.05), Inches(0.62), "主循环\n负责服务与管理", fill=ACCENT_SOFT)
    for a, b in [(q1, q2), (q2, q3)]:
        connect_right(slide, a, b)

    add_image_frame(slide, IMG_DIR / "速度环控制软件结构图.png", Inches(5.45), Inches(2.80), Inches(2.6), Inches(3.10))
    add_image_frame(slide, IMG_DIR / "速度环.png", Inches(8.45), Inches(3.10), Inches(3.55), Inches(2.60))
    add_note(slide, Inches(4.95), Inches(6.22), Inches(7.25), Inches(0.55), "推荐结束句：本系统的软件不是简单写了几个环，而是围绕 STM32 片上资源做了明确分工，最终形成可运行、可调试、可验证的完整控制平台。")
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
