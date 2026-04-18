from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_AUTO_SHAPE_TYPE, MSO_CONNECTOR, MSO_SHAPE
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(r"F:\Hard_Ware_Project\FOC")
PPT_DIR = ROOT / "FILE" / "答辩PPT"
OUTPUT = PPT_DIR / "软件部分_5页版.pptx"
ARCH_IMG = ROOT / "程序架构" / "控制软件总体架构.png"


BG = RGBColor(248, 248, 244)
TITLE = RGBColor(24, 48, 40)
ACCENT = RGBColor(45, 99, 83)
ACCENT_2 = RGBColor(210, 234, 226)
TEXT = RGBColor(54, 65, 61)
MUTED = RGBColor(104, 118, 112)
LINE = RGBColor(176, 198, 190)
WHITE = RGBColor(255, 255, 255)
HILITE = RGBColor(239, 245, 242)
WARN = RGBColor(233, 242, 236)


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


def add_title(slide, title, subtitle=None):
    add_top_bar(slide)
    tb = slide.shapes.add_textbox(Inches(0.45), Inches(0.28), Inches(9.8), Inches(0.7))
    tf = tb.text_frame
    p = tf.paragraphs[0]
    r = p.add_run()
    r.text = title
    r.font.size = Pt(26)
    r.font.bold = True
    r.font.color.rgb = TITLE
    r.font.name = "Microsoft YaHei"
    if subtitle:
        sb = slide.shapes.add_textbox(Inches(0.48), Inches(0.88), Inches(7.0), Inches(0.35))
        tf = sb.text_frame
        p = tf.paragraphs[0]
        r = p.add_run()
        r.text = subtitle
        r.font.size = Pt(10.5)
        r.font.color.rgb = MUTED
        r.font.name = "Microsoft YaHei"


def add_footer(slide, text="软件部分"):
    tb = slide.shapes.add_textbox(Inches(11.5), Inches(7.05), Inches(1.3), Inches(0.2))
    p = tb.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.RIGHT
    r = p.add_run()
    r.text = text
    r.font.size = Pt(9)
    r.font.color.rgb = MUTED
    r.font.name = "Microsoft YaHei"


def add_bullets(slide, x, y, w, h, items, title=None):
    if title:
        head = slide.shapes.add_textbox(x, y, w, Inches(0.3))
        p = head.text_frame.paragraphs[0]
        r = p.add_run()
        r.text = title
        r.font.size = Pt(16)
        r.font.bold = True
        r.font.color.rgb = ACCENT
        r.font.name = "Microsoft YaHei"
        y += Inches(0.35)
        h -= Inches(0.35)

    tb = slide.shapes.add_textbox(x, y, w, h)
    tf = tb.text_frame
    tf.word_wrap = True
    for idx, item in enumerate(items):
        p = tf.paragraphs[0] if idx == 0 else tf.add_paragraph()
        p.text = item
        p.level = 0
        p.space_after = Pt(8)
        p.font.size = Pt(16)
        p.font.color.rgb = TEXT
        p.font.name = "Microsoft YaHei"
        p.bullet = True


def add_round_rect(slide, x, y, w, h, text, fill=WHITE, line=LINE, font_size=16, bold=False):
    shape = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    shape.fill.solid()
    shape.fill.fore_color.rgb = fill
    shape.line.color.rgb = line
    shape.line.width = Pt(1.2)
    tf = shape.text_frame
    tf.clear()
    tf.word_wrap = True
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.size = Pt(font_size)
    r.font.bold = bold
    r.font.color.rgb = TITLE
    r.font.name = "Microsoft YaHei"
    return shape


def add_rect(slide, x, y, w, h, text, fill=WHITE, line=LINE, font_size=14, bold=False):
    shape = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.RECTANGLE, x, y, w, h)
    shape.fill.solid()
    shape.fill.fore_color.rgb = fill
    shape.line.color.rgb = line
    shape.line.width = Pt(1.0)
    tf = shape.text_frame
    tf.clear()
    tf.word_wrap = True
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.size = Pt(font_size)
    r.font.bold = bold
    r.font.color.rgb = TITLE
    r.font.name = "Microsoft YaHei"
    return shape


def add_small_caption(slide, x, y, w, text):
    tb = slide.shapes.add_textbox(x, y, w, Inches(0.25))
    p = tb.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.size = Pt(10)
    r.font.color.rgb = MUTED
    r.font.name = "Microsoft YaHei"


def connect(slide, a, b, kind="down"):
    if kind == "down":
        x1 = a.left + a.width / 2
        y1 = a.top + a.height
        x2 = b.left + b.width / 2
        y2 = b.top
    elif kind == "right":
        x1 = a.left + a.width
        y1 = a.top + a.height / 2
        x2 = b.left
        y2 = b.top + b.height / 2
    elif kind == "left":
        x1 = a.left
        y1 = a.top + a.height / 2
        x2 = b.left + b.width
        y2 = b.top + b.height / 2
    else:
        x1 = a.left + a.width / 2
        y1 = a.top + a.height / 2
        x2 = b.left + b.width / 2
        y2 = b.top + b.height / 2

    line = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, x1, y1, x2, y2)
    line.line.color.rgb = ACCENT
    line.line.width = Pt(1.4)
    line.line.end_arrowhead = True
    return line


def add_callout(slide, x, y, w, h, title, lines):
    box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, w, h)
    box.fill.solid()
    box.fill.fore_color.rgb = WARN
    box.line.color.rgb = ACCENT
    box.line.width = Pt(1.2)
    tf = box.text_frame
    tf.clear()
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.LEFT
    r = p.add_run()
    r.text = title
    r.font.size = Pt(12)
    r.font.bold = True
    r.font.color.rgb = ACCENT
    r.font.name = "Microsoft YaHei"
    for line in lines:
        p = tf.add_paragraph()
        p.text = line
        p.level = 0
        p.font.size = Pt(11)
        p.font.color.rgb = TEXT
        p.font.name = "Microsoft YaHei"


def build_slide_1(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "控制软件总体架构", "软件部分围绕“分层组织 + 中断驱动 + 双闭环控制 + 在线调试”展开")
    add_bullets(
        slide,
        Inches(0.6),
        Inches(1.35),
        Inches(4.0),
        Inches(4.8),
        [
            "分层结构：通信与调试层、控制算法层、数据采集层、底层驱动层。",
            "实时控制采用 TIM1 触发 ADC 注入采样，在 ADC 中断内执行关键控制链路。",
            "算法主线为速度外环 + 电流内环，CurrentLoop 负责组织双闭环控制流程。",
            "TuneControl、WaveTrace 与 Debug 为参数整定、波形观测和日志定位提供支撑。",
        ],
        title="软件设计思路",
    )
    if ARCH_IMG.exists():
        slide.shapes.add_picture(str(ARCH_IMG), Inches(5.0), Inches(1.35), width=Inches(7.7))
    add_round_rect(
        slide,
        Inches(0.7),
        Inches(6.15),
        Inches(12.0),
        Inches(0.58),
        "工程特点：模块边界清晰，控制链路实时性强，便于后续答辩中说明“软件如何支撑 FOC 闭环调速”。",
        fill=ACCENT_2,
        line=ACCENT_2,
        font_size=14,
        bold=True,
    )
    add_footer(slide)


def build_slide_2(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "软件运行机制", "初始化建立运行基础，ADC 中断负责实时闭环，主循环负责通信与调试服务")

    # Left: init flow
    add_small_caption(slide, Inches(0.8), Inches(1.18), Inches(3.4), "系统初始化流程")
    y = Inches(1.45)
    init_boxes = []
    for text in [
        "HAL 库与系统时钟初始化",
        "外设初始化\nGPIO / DMA / TIM / SPI / ADC / UART / I2C",
        "驱动器与传感器初始化\nDRV8323RS / Current_Sensor / TLE5012B",
        "启动 PWM 输出\n进入 CurrentLoop_Init",
        "完成零点与角度校准\n并装载默认运行模式",
        "进入主循环\nCDCTL / TuneControl / WaveTrace",
    ]:
        box = add_rect(slide, Inches(0.6), y, Inches(3.7), Inches(0.58), text, fill=WHITE, font_size=13)
        init_boxes.append(box)
        y += Inches(0.75)
    for a, b in zip(init_boxes, init_boxes[1:]):
        connect(slide, a, b, "down")

    # Right: realtime loop
    add_small_caption(slide, Inches(5.0), Inches(1.18), Inches(7.2), "实时控制闭环")
    top = add_round_rect(slide, Inches(7.25), Inches(1.35), Inches(2.8), Inches(0.55), "TIM1 触发 ADC 注入采样", fill=ACCENT_2, line=ACCENT, font_size=14, bold=True)
    mid = add_round_rect(slide, Inches(7.25), Inches(2.2), Inches(2.8), Inches(0.55), "ADC 中断进入", fill=WHITE, font_size=15, bold=True)
    connect(slide, top, mid, "down")
    left = add_rect(slide, Inches(4.95), Inches(3.05), Inches(2.2), Inches(0.72), "电流/母线电压更新", fill=WHITE, font_size=13)
    center = add_rect(slide, Inches(7.4), Inches(3.05), Inches(2.5), Inches(0.72), "角度/转速更新\n与状态量重构", fill=WHITE, font_size=13)
    right = add_rect(slide, Inches(10.15), Inches(3.05), Inches(2.0), Inches(0.72), "WaveTrace\n关键量缓存", fill=WHITE, font_size=13)
    connect(slide, mid, left, "custom")
    connect(slide, mid, center, "down")
    connect(slide, mid, right, "custom")

    ctl = add_round_rect(slide, Inches(7.1), Inches(4.15), Inches(3.1), Inches(0.7), "CurrentLoop_Step\n速度环更新 + d/q 轴 PI 调节", fill=ACCENT_2, line=ACCENT, font_size=14, bold=True)
    sv = add_rect(slide, Inches(7.1), Inches(5.1), Inches(3.1), Inches(0.68), "反 Park + SVPWM + PWM 更新", fill=WHITE, font_size=13)
    bottom = add_rect(slide, Inches(7.1), Inches(5.95), Inches(3.1), Inches(0.58), "切换下一周期采样组合", fill=WHITE, font_size=13)
    connect(slide, center, ctl, "down")
    connect(slide, ctl, sv, "down")
    connect(slide, sv, bottom, "down")

    note = slide.shapes.add_textbox(Inches(4.85), Inches(6.25), Inches(7.5), Inches(0.5))
    p = note.text_frame.paragraphs[0]
    p.text = "答辩要点：核心控制在 ADC 中断中完成，主循环只承担通信与观测任务，避免辅助任务干扰实时闭环。"
    p.font.size = Pt(12)
    p.font.color.rgb = TEXT
    p.font.name = "Microsoft YaHei"
    add_footer(slide)


def build_slide_3(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "双闭环控制软件实现", "Current_Sensor、FOC、CurrentLoop、SpeedLoop 与 PID 模块共同构成控制主链路")

    add_small_caption(slide, Inches(0.6), Inches(1.15), Inches(5.8), "电流环控制软件结构")
    c1 = add_rect(slide, Inches(0.65), Inches(1.45), Inches(1.5), Inches(0.62), "相电流采样", fill=WHITE, font_size=13)
    c2 = add_rect(slide, Inches(2.35), Inches(1.45), Inches(1.85), Inches(0.62), "三相电流重构\n+ dq 电流计算", fill=WHITE, font_size=13)
    c3 = add_rect(slide, Inches(4.45), Inches(1.45), Inches(1.7), Inches(0.62), "d/q 轴 PI", fill=ACCENT_2, line=ACCENT, font_size=14, bold=True)
    c4 = add_rect(slide, Inches(0.95), Inches(2.5), Inches(1.85), Inches(0.62), "母线电压补偿", fill=WHITE, font_size=13)
    c5 = add_rect(slide, Inches(3.05), Inches(2.5), Inches(1.85), Inches(0.62), "InvPark + SVPWM", fill=WHITE, font_size=13)
    c6 = add_rect(slide, Inches(5.15), Inches(2.5), Inches(1.35), Inches(0.62), "PWM 更新", fill=WHITE, font_size=13)
    c7 = add_rect(slide, Inches(2.45), Inches(3.55), Inches(2.2), Inches(0.62), "采样组合切换", fill=WHITE, font_size=13)
    for a, b in [(c1, c2), (c2, c3), (c4, c5), (c5, c6)]:
        connect(slide, a, b, "right")
    connect(slide, c3, c4, "custom")
    connect(slide, c3, c5, "custom")
    connect(slide, c6, c7, "custom")
    add_callout(slide, Inches(0.7), Inches(4.55), Inches(2.7), Inches(1.0), "电流环 PI 参数", ["d 轴：Kp=0.07", "d 轴：Ki=50.0", "q 轴：Kp=0.10 / Ki=50.0"])

    add_small_caption(slide, Inches(7.0), Inches(1.15), Inches(5.6), "速度环控制软件结构")
    s1 = add_rect(slide, Inches(7.2), Inches(1.45), Inches(1.7), Inches(0.62), "目标速度命令\nrpm_cmd", fill=WHITE, font_size=13)
    s2 = add_rect(slide, Inches(9.15), Inches(1.45), Inches(1.6), Inches(0.62), "斜坡处理\nrpm_ramp", fill=WHITE, font_size=13)
    s3 = add_rect(slide, Inches(11.0), Inches(1.45), Inches(1.55), Inches(0.62), "速度 PI", fill=ACCENT_2, line=ACCENT, font_size=14, bold=True)
    s4 = add_rect(slide, Inches(8.1), Inches(2.55), Inches(1.8), Inches(0.62), "iq_target", fill=WHITE, font_size=13)
    s5 = add_rect(slide, Inches(10.2), Inches(2.55), Inches(2.0), Inches(0.62), "送入 CurrentLoop", fill=WHITE, font_size=13)
    sfb = add_rect(slide, Inches(8.55), Inches(3.65), Inches(3.0), Inches(0.62), "TLE5012B 速度反馈", fill=WHITE, font_size=13)
    connect(slide, s1, s2, "right")
    connect(slide, s2, s3, "right")
    connect(slide, s3, s4, "custom")
    connect(slide, s4, s5, "right")
    connect(slide, sfb, s3, "custom")
    add_callout(slide, Inches(7.2), Inches(4.55), Inches(2.5), Inches(1.0), "速度环默认参数", ["Kp=0.02", "Ki=2.0", "Kd=0", "update_divider=5"])
    add_callout(slide, Inches(9.95), Inches(4.55), Inches(2.6), Inches(1.0), "默认目标与约束", ["目标速度：1200 rpm", "加速度：600 rpm/s", "Iq 限幅：3000"])
    add_footer(slide)


def build_slide_4(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "通信与调试功能", "TuneControl、WaveTrace 与 Debug 通过 CDCTL 共享底层通信链路，支撑在线调参和状态观测")

    top = add_round_rect(slide, Inches(5.55), Inches(1.15), Inches(2.3), Inches(0.6), "上位机 / Web Viewer", fill=ACCENT_2, line=ACCENT, font_size=15, bold=True)
    center = add_round_rect(slide, Inches(5.45), Inches(2.35), Inches(2.5), Inches(0.7), "CDCTL 模块\nSPI2 + CDBUS/CDNET", fill=WHITE, font_size=15, bold=True)
    tune = add_rect(slide, Inches(0.9), Inches(4.0), Inches(2.4), Inches(0.72), "TuneControl\n在线参数整定", fill=WHITE, font_size=14)
    debug = add_rect(slide, Inches(5.15), Inches(4.0), Inches(2.1), Inches(0.72), "Debug\n串口日志输出", fill=WHITE, font_size=14)
    wave = add_rect(slide, Inches(9.15), Inches(4.0), Inches(2.4), Inches(0.72), "WaveTrace\n波形跟踪上传", fill=WHITE, font_size=14)
    main = add_rect(slide, Inches(5.15), Inches(5.55), Inches(2.1), Inches(0.72), "控制软件主程序", fill=WHITE, font_size=14)

    for b in [center]:
        connect(slide, top, b, "down")
    for b in [tune, debug, wave]:
        connect(slide, center, b, "custom")
    connect(slide, main, debug, "custom")
    connect(slide, main, wave, "custom")
    connect(slide, tune, main, "custom")

    add_small_caption(slide, Inches(0.85), Inches(4.78), Inches(2.5), "Kp / Ki / Kd、目标速度、加速度、Iq 限幅")
    add_small_caption(slide, Inches(4.95), Inches(4.78), Inches(2.5), "启动日志、校准信息、故障定位")
    add_small_caption(slide, Inches(8.85), Inches(4.78), Inches(2.9), "ia/ib/ic、id/iq、va/vb/vc、速度与角度")

    add_bullets(
        slide,
        Inches(0.65),
        Inches(5.85),
        Inches(11.9),
        Inches(0.55),
        [
            "当前固件支持 port 2 波形上传、port 3 在线调参；支持 rollback / restore default，便于答辩时演示参数修改与状态回读。"
        ],
    )
    add_footer(slide)


def build_slide_5(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    set_bg(slide)
    add_title(slide, "软件部分总结与答辩要点", "从总体架构、运行机制到双闭环和调试工具，软件侧已形成完整闭环实现")

    cards = [
        ("实时性", "TIM1 触发 ADC 注入采样，电流环关键链路在 ADC 中断内执行，保证控制周期一致性。"),
        ("工程化", "软件中加入零点校准、角度校准、母线电压补偿、死区补偿和采样组合切换等工程处理。"),
        ("可观测性", "WaveTrace 可上传电流、速度、电压、角度等关键变量，TuneControl 可在线读取与修改速度环参数。"),
        ("可扩展性", "PID 模块复用于速度环与电流环；分层组织清晰，便于后续替换上位机或增加保护策略。"),
    ]
    positions = [
        (Inches(0.75), Inches(1.45)),
        (Inches(6.85), Inches(1.45)),
        (Inches(0.75), Inches(3.55)),
        (Inches(6.85), Inches(3.55)),
    ]
    for (title, body), (x, y) in zip(cards, positions):
        box = slide.shapes.add_shape(MSO_AUTO_SHAPE_TYPE.ROUNDED_RECTANGLE, x, y, Inches(5.5), Inches(1.55))
        box.fill.solid()
        box.fill.fore_color.rgb = WHITE
        box.line.color.rgb = LINE
        box.line.width = Pt(1.2)
        tf = box.text_frame
        tf.word_wrap = True
        p = tf.paragraphs[0]
        r = p.add_run()
        r.text = title
        r.font.size = Pt(18)
        r.font.bold = True
        r.font.color.rgb = ACCENT
        r.font.name = "Microsoft YaHei"
        p = tf.add_paragraph()
        p.text = body
        p.font.size = Pt(13)
        p.font.color.rgb = TEXT
        p.font.name = "Microsoft YaHei"

    add_round_rect(
        slide,
        Inches(0.9),
        Inches(5.85),
        Inches(11.6),
        Inches(0.72),
        "答辩口径建议：先讲“为什么这样分层”，再讲“ADC 中断里的实时闭环”，最后用在线调参与波形观测证明软件具备工程实用性。",
        fill=ACCENT_2,
        line=ACCENT_2,
        font_size=15,
        bold=True,
    )
    add_footer(slide)


def main():
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)
    build_slide_1(prs)
    build_slide_2(prs)
    build_slide_3(prs)
    build_slide_4(prs)
    build_slide_5(prs)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    prs.save(str(OUTPUT))
    print(OUTPUT)


if __name__ == "__main__":
    main()
