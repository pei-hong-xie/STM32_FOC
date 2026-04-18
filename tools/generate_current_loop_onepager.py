from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_SHAPE
from pptx.enum.text import PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
IMG = ROOT / "FILE" / "答辩PPT" / "图片" / "软件部分" / "电流环.png"
OUT = ROOT / "FILE" / "答辩PPT" / "电流环构造_单页.pptx"

BLACK = RGBColor(28, 28, 28)
GRAY = RGBColor(105, 105, 105)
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

    tb = slide.shapes.add_textbox(Inches(0.48), Inches(0.28), Inches(8.8), Inches(0.45))
    p = tb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(24)
    r.font.bold = True
    r.font.color.rgb = BLACK

    sb = slide.shapes.add_textbox(Inches(0.5), Inches(0.78), Inches(10.8), Inches(0.26))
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


def add_pill(slide, x, y, w, h, text, fill, color):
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
    r.font.size = Pt(11.5)
    r.font.bold = True
    r.font.color.rgb = color


def add_card(slide, x, y, w, h, title, bullets, accent=BLUE, fill=LIGHT):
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
    r.font.size = Pt(14.5)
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
        p.font.size = Pt(12.5)
        p.font.color.rgb = BLACK


def add_image_frame(slide, path, x, y, w, h):
    frame = slide.shapes.add_shape(
        MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE,
        x - Inches(0.03),
        y - Inches(0.03),
        w + Inches(0.06),
        h + Inches(0.06),
    )
    frame.fill.solid()
    frame.fill.fore_color.rgb = WHITE
    frame.line.color.rgb = MID
    frame.line.width = Pt(1.0)
    slide.shapes.add_picture(str(path), x, y, width=w, height=h)


def add_note(slide, x, y, w, h, text):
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
    r.font.size = Pt(12)
    r.font.bold = True
    r.font.color.rgb = BLACK


def main():
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    slide.background.fill.solid()
    slide.background.fill.fore_color.rgb = WHITE

    add_title(
        slide,
        "当前工程中的电流环是怎样构造的",
        "围绕 TIM1、ADC1/ADC2、SPI1 和 ADC1_2 中断构成快速内环控制链路",
    )

    add_pill(slide, Inches(0.55), Inches(1.34), Inches(1.75), Inches(0.38), "TIM1 触发", BLUE_LIGHT, BLUE)
    add_pill(slide, Inches(2.45), Inches(1.34), Inches(2.00), Inches(0.38), "ADC 注入采样", GREEN_LIGHT, GREEN)
    add_pill(slide, Inches(4.60), Inches(1.34), Inches(1.85), Inches(0.38), "dq 双 PI", ORANGE_LIGHT, ORANGE)
    add_pill(slide, Inches(6.60), Inches(1.34), Inches(1.75), Inches(0.38), "SVPWM 输出", BLUE_LIGHT, BLUE)

    add_card(
        slide,
        Inches(0.5), Inches(1.9), Inches(4.2), Inches(3.9),
        "工程中的电流环主链路",
        [
            "TIM1 采用中心对齐 PWM，TRGO2=OC5REF，用作 ADC1/ADC2 注入通道触发源。",
            "ADC1_2_IRQHandler 进入后，先读取两路相电流原始值，再更新母线电压与角度反馈。",
            "Current_Sensor 中完成两电阻采样重构、Clarke/Park 变换，得到 id、iq。",
            "CurrentLoop_Step 中再执行 d/q 轴 PI、InvPark、SVPWM、死区补偿和 PWM 刷新。",
        ],
        accent=BLUE,
        fill=LIGHT,
    )

    add_image_frame(slide, IMG, Inches(4.95), Inches(1.92), Inches(7.8), Inches(3.9))

    add_card(
        slide,
        Inches(0.5), Inches(5.98), Inches(12.25), Inches(0.92),
        "答辩时建议这样概括",
        [
            "当前工程中的电流环本质上是“TIM1 触发 ADC 采样，ADC 中断完成电流反馈计算与 d/q 双 PI 调节，随后通过 InvPark 与 SVPWM 更新三相 PWM”的快速内环；同时还结合了母线电压补偿、死区补偿和 ADC 采样组合动态切换等工程措施。"
        ],
        accent=GREEN,
        fill=GREEN_LIGHT,
    )

    prs.save(str(OUT))
    print(OUT)


if __name__ == "__main__":
    main()
