from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_SHAPE
from pptx.enum.text import PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
OUT = ROOT / "FILE" / "答辩PPT" / "初始化流程_单页.pptx"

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

    sb = slide.shapes.add_textbox(Inches(0.5), Inches(0.78), Inches(11.6), Inches(0.26))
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


def add_step(slide, x, y, w, h, idx, title, text, fill, accent):
    box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    box.fill.solid()
    box.fill.fore_color.rgb = fill
    box.line.color.rgb = fill

    idx_box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.OVAL, x + Inches(0.08), y + Inches(0.10), Inches(0.36), Inches(0.36))
    idx_box.fill.solid()
    idx_box.fill.fore_color.rgb = accent
    idx_box.line.color.rgb = accent
    p = idx_box.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = str(idx)
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(11)
    r.font.bold = True
    r.font.color.rgb = WHITE

    tb = slide.shapes.add_textbox(x + Inches(0.55), y + Inches(0.08), w - Inches(0.68), h - Inches(0.16))
    tf = tb.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(13)
    r.font.bold = True
    r.font.color.rgb = BLACK
    p.space_after = Pt(4)
    p = tf.add_paragraph()
    p.text = text
    p.font.name = "Microsoft YaHei"
    p.font.size = Pt(11.5)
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


def main():
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    slide.background.fill.solid()
    slide.background.fill.fore_color.rgb = WHITE

    add_title(
        slide,
        "当前工程中的初始化部分是怎样做的",
        "初始化不是只开外设，而是沿着控制链路逐步建立“采样、执行、标定、通信”四类能力",
    )

    add_card(
        slide, Inches(0.5), Inches(1.42), Inches(4.15), Inches(1.55),
        "初始化主线",
        [
            "MCU 基础初始化",
            "控制链路初始化",
            "标定初始化",
            "通信与调试初始化",
        ],
        BLUE, BLUE_LIGHT
    )

    add_step(
        slide, Inches(4.9), Inches(1.42), Inches(3.75), Inches(1.15), 1,
        "MCU 基础初始化",
        "main.c 中先执行 HAL_Init、SystemClock_Config，再初始化 GPIO、DMA、TIM1、SPI1/2/3、USART3、ADC1/2 和 I2C1。",
        BLUE_LIGHT, BLUE
    )
    add_step(
        slide, Inches(8.9), Inches(1.42), Inches(3.95), Inches(1.15), 2,
        "控制链路初始化",
        "随后依次执行 DRV8323RS_Init、Current_Sensor_Init、TLE5012B_Init、PWM_Start，为驱动、采样和位置反馈链路建立运行条件。",
        GREEN_LIGHT, GREEN
    )
    add_step(
        slide, Inches(4.9), Inches(2.85), Inches(3.75), Inches(1.35), 3,
        "标定初始化",
        "CurrentLoop_Init 不仅初始化电流环和速度环参数，还完成 ADC 零点校准、角度校准、相序识别和默认运行模式装载。",
        ORANGE_LIGHT, ORANGE
    )
    add_step(
        slide, Inches(8.9), Inches(2.85), Inches(3.95), Inches(1.35), 4,
        "通信与调试初始化",
        "若 APP_ENABLE_COMM 打开，初始化结束后继续执行 CDCTL_Init、TuneControl_Init 和 WaveTrace_Init，最后进入主循环。",
        BLUE_LIGHT, BLUE
    )

    add_card(
        slide, Inches(0.5), Inches(3.25), Inches(4.15), Inches(2.1),
        "每一段初始化在解决什么问题",
        [
            "基础初始化：让片上资源具备可用的时钟、GPIO 和外设状态。",
            "控制链路初始化：让驱动器、采样和位置反馈真正接上控制主链路。",
            "标定初始化：建立准确的电流和角度参考，保证 FOC 可用。",
            "通信初始化：为在线调参与波形监测提供辅助支撑。",
        ],
        GREEN, GREEN_LIGHT
    )

    add_card(
        slide, Inches(4.9), Inches(4.48), Inches(7.95), Inches(1.05),
        "初始化顺序为什么这样安排",
        [
            "因为电机控制不是“先写环再说”，而是必须先让外设可用，再让驱动与采样链路跑起来，最后在标定完成后才允许进入闭环运行。",
        ],
        ORANGE, LIGHT
    )

    add_card(
        slide, Inches(4.9), Inches(5.72), Inches(7.95), Inches(0.72),
        "代码入口",
        [
            "主初始化顺序集中在 main.c；真正最关键的控制初始化核心在 CurrentLoop_Init()。",
        ],
        BLUE, LIGHT
    )

    add_summary(
        slide, Inches(0.6), Inches(6.62), Inches(12.1), Inches(0.43),
        "一句话概括：当前工程初始化按“外设资源 → 控制链路 → 标定 → 通信调试”顺序展开，其中 CurrentLoop_Init 是把电机控制真正带入可运行状态的关键步骤。"
    )

    prs.save(str(OUT))
    print(OUT)


if __name__ == "__main__":
    main()
