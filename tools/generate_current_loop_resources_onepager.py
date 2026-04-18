from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_SHAPE
from pptx.enum.text import PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
OUT = ROOT / "FILE" / "答辩PPT" / "电流环使用的MCU资源_单页.pptx"

BLACK = RGBColor(28, 28, 28)
GRAY = RGBColor(98, 98, 98)
LIGHT = RGBColor(245, 247, 250)
MID = RGBColor(218, 224, 230)
BLUE = RGBColor(46, 91, 170)
BLUE_LIGHT = RGBColor(231, 239, 252)
GREEN = RGBColor(34, 126, 92)
GREEN_LIGHT = RGBColor(228, 244, 238)
ORANGE = RGBColor(215, 120, 20)
ORANGE_LIGHT = RGBColor(255, 241, 224)
WHITE = RGBColor(255, 255, 255)


def add_title(slide, title, subtitle):
    top = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(0), Inches(0), Inches(13.333), Inches(0.12))
    top.fill.solid()
    top.fill.fore_color.rgb = BLUE
    top.line.fill.background()

    tb = slide.shapes.add_textbox(Inches(0.48), Inches(0.28), Inches(9.0), Inches(0.45))
    p = tb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(24)
    r.font.bold = True
    r.font.color.rgb = BLACK

    sb = slide.shapes.add_textbox(Inches(0.5), Inches(0.78), Inches(11.7), Inches(0.26))
    p = sb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = subtitle
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(10.5)
    r.font.color.rgb = GRAY

    line = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(0.45), Inches(1.15), Inches(12.0), Inches(0.03))
    line.fill.solid()
    line.fill.fore_color.rgb = MID
    line.line.fill.background()


def add_card(slide, x, y, w, h, title, lines, accent, fill):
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
    r.font.size = Pt(14.2)
    r.font.bold = True
    r.font.color.rgb = accent
    p.space_after = Pt(6)

    for line in lines:
        p = tf.add_paragraph()
        p.text = line
        p.bullet = True
        p.level = 0
        p.space_after = Pt(5)
        p.font.name = "Microsoft YaHei"
        p.font.size = Pt(12.2)
        p.font.color.rgb = BLACK


def add_summary(slide, x, y, w, h, text):
    box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    box.fill.solid()
    box.fill.fore_color.rgb = WHITE
    box.line.color.rgb = MID
    box.line.width = Pt(1.0)
    tf = box.text_frame
    tf.clear()
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(12.3)
    r.font.bold = True
    r.font.color.rgb = BLACK


def add_tag(slide, x, y, w, h, text, fill, color):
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
    r.font.size = Pt(11.2)
    r.font.bold = True
    r.font.color.rgb = color


def main():
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    slide.background.fill.solid()
    slide.background.fill.fore_color.rgb = WHITE

    add_title(
        slide,
        "当前工程中的电流环使用了哪些 MCU 资源",
        "从资源分工角度解释电流环如何被 TIM1、ADC、SPI 和中断链路共同支撑",
    )

    add_tag(slide, Inches(0.55), Inches(1.35), Inches(1.35), Inches(0.38), "时间基准", BLUE_LIGHT, BLUE)
    add_tag(slide, Inches(2.05), Inches(1.35), Inches(1.35), Inches(0.38), "采样反馈", GREEN_LIGHT, GREEN)
    add_tag(slide, Inches(3.55), Inches(1.35), Inches(1.35), Inches(0.38), "控制中断", ORANGE_LIGHT, ORANGE)
    add_tag(slide, Inches(5.05), Inches(1.35), Inches(1.55), Inches(0.38), "位置接口", BLUE_LIGHT, BLUE)
    add_tag(slide, Inches(6.80), Inches(1.35), Inches(1.55), Inches(0.38), "执行输出", GREEN_LIGHT, GREEN)
    add_tag(slide, Inches(8.55), Inches(1.35), Inches(1.95), Inches(0.38), "计算资源", ORANGE_LIGHT, ORANGE)

    add_card(
        slide, Inches(0.5), Inches(1.9), Inches(4.0), Inches(1.6),
        "1. TIM1",
        [
            "产生三相中心对齐 PWM 输出。",
            "通过 TRGO2 触发 ADC 注入采样，是电流环的时间基准。",
        ],
        BLUE, BLUE_LIGHT
    )
    add_card(
        slide, Inches(4.7), Inches(1.9), Inches(4.0), Inches(1.6),
        "2. ADC1 与 ADC2",
        [
            "注入通道同步采两路相电流。",
            "常规通道低频更新母线电压。",
        ],
        GREEN, GREEN_LIGHT
    )
    add_card(
        slide, Inches(8.9), Inches(1.9), Inches(3.95), Inches(1.6),
        "3. ADC1_2_IRQn",
        [
            "这是电流环真正运行的核心中断。",
            "中断中完成采样读取、角度更新、电流重构和 CurrentLoop_Step 调用。",
        ],
        ORANGE, ORANGE_LIGHT
    )

    add_card(
        slide, Inches(0.5), Inches(3.75), Inches(4.0), Inches(1.6),
        "4. SPI1",
        [
            "用于读取 TLE5012B 编码器角度。",
            "为电流环提供机械角、电角度和速度反馈。",
        ],
        BLUE, BLUE_LIGHT
    )
    add_card(
        slide, Inches(4.7), Inches(3.75), Inches(4.0), Inches(1.6),
        "5. GPIO / PWM 引脚",
        [
            "PA8 / PA9 / PA10 等引脚输出三相 PWM。",
            "编码器和驱动芯片的片选/控制引脚也依赖 GPIO。",
        ],
        GREEN, GREEN_LIGHT
    )
    add_card(
        slide, Inches(8.9), Inches(3.75), Inches(3.95), Inches(1.6),
        "6. CPU / FPU",
        [
            "在中断里完成 Clarke / Park、dq 双 PI、InvPark、SVPWM、死区补偿等计算。",
            "这是电流环的软件计算资源。",
        ],
        ORANGE, ORANGE_LIGHT
    )

    add_card(
        slide, Inches(0.5), Inches(5.58), Inches(12.35), Inches(0.85),
        "补充说明",
        [
            "当前电流环主链路本身并不依赖 DMA；SPI1 编码器 DMA 方案代码中有预留，但当前默认未启用。",
        ],
        BLUE, LIGHT
    )

    add_summary(
        slide, Inches(0.6), Inches(6.55), Inches(12.1), Inches(0.45),
        "一句话概括：当前工程中的电流环主要依赖 TIM1、ADC1/ADC2、ADC1_2 中断和 SPI1 编码器接口来实现，其中 TIM1 提供节拍与 PWM，ADC 提供电流采样，SPI1 提供角度反馈，而核心运算在 ADC1_2_IRQn 中断中完成。"
    )

    prs.save(str(OUT))
    print(OUT)


if __name__ == "__main__":
    main()
