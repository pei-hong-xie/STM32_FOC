from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_SHAPE
from pptx.enum.text import PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
OUT = ROOT / "FILE" / "答辩PPT" / "电流环构造_单页_纯文本版.pptx"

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

    tb = slide.shapes.add_textbox(Inches(0.48), Inches(0.28), Inches(8.8), Inches(0.45))
    p = tb.text_frame.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(24)
    r.font.bold = True
    r.font.color.rgb = BLACK

    sb = slide.shapes.add_textbox(Inches(0.5), Inches(0.78), Inches(11.5), Inches(0.26))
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


def add_section(slide, x, y, w, h, idx, title, text, fill, accent):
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
    r.text = f"{idx}. {title}"
    r.font.name = "Microsoft YaHei"
    r.font.size = Pt(14.5)
    r.font.bold = True
    r.font.color.rgb = accent
    p.space_after = Pt(7)

    p = tf.add_paragraph()
    p.text = text
    p.space_after = Pt(0)
    p.font.name = "Microsoft YaHei"
    p.font.size = Pt(12.3)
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
    r.font.size = Pt(12.6)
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
        "这一页不放结构图，直接围绕工程中的触发方式、反馈链路和控制实现来讲",
    )

    add_section(
        slide, Inches(0.5), Inches(1.45), Inches(4.05), Inches(1.35),
        1, "触发方式",
        "电流环不是在主循环里运行，而是由 TIM1 触发 ADC 注入采样，再由 ADC1_2 中断驱动。TIM1 工作在中心对齐 PWM 模式，TRGO2 配置为 OC5REF，用作 ADC1/ADC2 注入通道的硬件触发源。",
        BLUE_LIGHT, BLUE
    )
    add_section(
        slide, Inches(4.75), Inches(1.45), Inches(4.05), Inches(1.35),
        2, "电流反馈获取",
        "工程采用两电阻采样方式。ADC 中断中先读取两路相电流原始值，再根据当前采样组合重构出 ia、ib、ic，并完成 ADC 偏置补偿和电机接线反相处理。",
        GREEN_LIGHT, GREEN
    )
    add_section(
        slide, Inches(9.0), Inches(1.45), Inches(3.85), Inches(1.35),
        3, "角度进入电流环",
        "在同一个 ADC 中断周期内，软件还会通过 SPI1 读取 TLE5012B 角度，更新机械角、转速和电角度。这个 angle_elec 既用于 Park 变换，也用于后续的 InvPark。",
        ORANGE_LIGHT, ORANGE
    )
    add_section(
        slide, Inches(0.5), Inches(3.00), Inches(6.15), Inches(1.55),
        4, "dq 双 PI 本体",
        "Current_Sensor 在完成 Clarke / Park 变换后得到 id、iq。真正的电流环由 CurrentLoop_Step 实现，其中对 d 轴和 q 轴分别设置独立 PI 控制器，输出 vd、vq，形成典型的 dq 双 PI 电流内环结构。",
        LIGHT, BLUE
    )
    add_section(
        slide, Inches(6.85), Inches(3.00), Inches(6.0), Inches(1.55),
        5, "调制与输出",
        "PI 输出的 vd、vq 不会直接作用于电机，而是依次经过 InvPark、SVPWM 和死区补偿，再换算为 TIM1 三相比较值，最终更新 PWM 占空比，实现对逆变器的控制。",
        LIGHT, GREEN
    )
    add_section(
        slide, Inches(0.5), Inches(4.80), Inches(12.35), Inches(1.15),
        6, "工程化处理",
        "这套电流环不是只停留在理论 dq PI 上。代码中还额外加入了母线电压补偿、ADC 采样组合动态切换、零点校准、角度校准和相序识别等工程措施，使其更适合真实硬件运行。",
        LIGHT, ORANGE
    )

    add_summary(
        slide, Inches(0.6), Inches(6.18), Inches(12.1), Inches(0.58),
        "一句话概括：当前工程中的电流环是一个由 TIM1 + ADC1/ADC2 + 角度反馈 + dq 双 PI + SVPWM 组成的快速内环，并通过 ADC 中断统一完成采样、计算和 PWM 更新。"
    )

    prs.save(str(OUT))
    print(OUT)


if __name__ == "__main__":
    main()
