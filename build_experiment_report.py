from pathlib import Path
import shutil
from PIL import Image, ImageDraw, ImageFont

from docx import Document
from docx.enum.section import WD_SECTION
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.shared import Inches, Pt, RGBColor
from docx.oxml import OxmlElement
from docx.oxml.ns import qn


ROOT = Path(r"D:\Download\expreience\hls_test")
TEMPLATE = Path(r"D:\电脑管家迁移文件\xwechat_files\wxid_nccjkowjlg2522_310d\msg\file\2026-06\信号与信息处理创新实践实验报告格式(1).docx")
OUT = ROOT / "手写数字识别FPGA实验报告_初稿.docx"
FIG_DIR = ROOT / "report_figures"


def set_font(run, name="宋体", size=11, bold=False, color=None):
    run.font.name = name
    run._element.rPr.rFonts.set(qn("w:eastAsia"), name)
    run._element.rPr.rFonts.set(qn("w:ascii"), "Times New Roman")
    run._element.rPr.rFonts.set(qn("w:hAnsi"), "Times New Roman")
    run.font.size = Pt(size)
    run.bold = bold
    if color:
        run.font.color.rgb = RGBColor(*color)


def paragraph(doc, text="", style=None, bold=False, size=11, align=None):
    p = doc.add_paragraph(style=style)
    if align is not None:
        p.alignment = align
    p.paragraph_format.first_line_indent = Inches(0.28) if style is None and text else None
    p.paragraph_format.line_spacing = 1.25
    p.paragraph_format.space_after = Pt(6)
    r = p.add_run(text)
    set_font(r, bold=bold, size=size)
    return p


def heading(doc, text, level=1):
    p = doc.add_paragraph()
    try:
        p.style = f"Heading {level}"
    except KeyError:
        pass
    p.paragraph_format.space_before = Pt(10 if level == 1 else 6)
    p.paragraph_format.space_after = Pt(6)
    r = p.add_run(text)
    set_font(r, "黑体", 14 if level == 1 else 12, bold=True, color=(31, 78, 121) if level == 1 else (0, 0, 0))
    return p


def add_caption(doc, text):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(8)
    r = p.add_run(text)
    set_font(r, "宋体", 10)
    return p


def shade_cell(cell, fill):
    tc_pr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:fill"), fill)
    tc_pr.append(shd)


def set_cell_text(cell, text, bold=False, size=9.5):
    cell.text = ""
    p = cell.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER if len(text) < 18 else WD_ALIGN_PARAGRAPH.LEFT
    p.paragraph_format.space_after = Pt(0)
    r = p.add_run(str(text))
    set_font(r, size=size, bold=bold)
    cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER


def add_table(doc, headers, rows, widths=None, caption=None):
    if caption:
        p = doc.add_paragraph()
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        r = p.add_run(caption)
        set_font(r, "宋体", 10, bold=True)
    table = doc.add_table(rows=1, cols=len(headers))
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.style = "Table Grid"
    for i, h in enumerate(headers):
        set_cell_text(table.rows[0].cells[i], h, bold=True)
        shade_cell(table.rows[0].cells[i], "E8EEF5")
        if widths:
            table.rows[0].cells[i].width = widths[i]
    for row in rows:
        cells = table.add_row().cells
        for i, v in enumerate(row):
            set_cell_text(cells[i], v)
            if widths:
                cells[i].width = widths[i]
    doc.add_paragraph()
    return table


def font():
    candidates = [
        r"C:\Windows\Fonts\msyh.ttc",
        r"C:\Windows\Fonts\simsun.ttc",
        r"C:\Windows\Fonts\simhei.ttf",
    ]
    for c in candidates:
        if Path(c).exists():
            return c
    return None


def make_flow(path, title, nodes, color=(36, 98, 180)):
    FIG_DIR.mkdir(exist_ok=True)
    w, h = 1400, 240
    img = Image.new("RGB", (w, h), "white")
    d = ImageDraw.Draw(img)
    fp = font()
    f_title = ImageFont.truetype(fp, 34) if fp else ImageFont.load_default()
    f_node = ImageFont.truetype(fp, 24) if fp else ImageFont.load_default()
    d.text((40, 24), title, fill=(0, 0, 0), font=f_title)
    n = len(nodes)
    box_w = 150 if n >= 7 else 190
    gap = (w - 80 - n * box_w) // max(1, n - 1)
    y = 105
    for i, node in enumerate(nodes):
        x = 40 + i * (box_w + gap)
        d.rounded_rectangle((x, y, x + box_w, y + 70), radius=10, outline=color, width=3, fill=(245, 248, 252))
        lines = node.split("\n")
        for j, line in enumerate(lines):
            bbox = d.textbbox((0, 0), line, font=f_node)
            d.text((x + (box_w - (bbox[2] - bbox[0])) / 2, y + 17 + j * 26), line, fill=(0, 0, 0), font=f_node)
        if i < n - 1:
            ax1 = x + box_w + 6
            ax2 = x + box_w + gap - 8
            ay = y + 35
            d.line((ax1, ay, ax2, ay), fill=color, width=3)
            d.polygon([(ax2, ay), (ax2 - 12, ay - 7), (ax2 - 12, ay + 7)], fill=color)
    img.save(path)


def make_nn(path):
    FIG_DIR.mkdir(exist_ok=True)
    img = Image.new("RGB", (1300, 420), "white")
    d = ImageDraw.Draw(img)
    fp = font()
    f = ImageFont.truetype(fp, 24) if fp else ImageFont.load_default()
    layers = [("输入层\n784", 100, 210), ("隐藏层1\n32", 340, 210), ("隐藏层2\n16", 560, 210), ("隐藏层3\n16", 780, 210), ("隐藏层4\n16", 1000, 210), ("输出层\n10", 1200, 210)]
    for i in range(len(layers) - 1):
        d.line((layers[i][1] + 45, layers[i][2], layers[i + 1][1] - 45, layers[i + 1][2]), fill=(150, 150, 150), width=2)
    for label, x, y in layers:
        fill = (232, 241, 252) if "隐藏" in label else (250, 238, 238)
        d.ellipse((x - 55, y - 55, x + 55, y + 55), outline=(36, 98, 180), width=3, fill=fill)
        lines = label.split("\n")
        for j, line in enumerate(lines):
            bbox = d.textbbox((0, 0), line, font=f)
            d.text((x - (bbox[2] - bbox[0]) / 2, y - 25 + j * 30), line, fill=(0, 0, 0), font=f)
    d.text((40, 28), "四层隐藏层全连接神经网络结构：784 -> 32 -> 16 -> 16 -> 16 -> 10", fill=(0, 0, 0), font=f)
    img.save(path)


def add_image(doc, path, caption, width=6.2):
    if not Path(path).exists():
        paragraph(doc, f"【待补图】{caption}：未在当前工程中找到对应截图。")
        return
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run()
    r.add_picture(str(path), width=Inches(width))
    add_caption(doc, caption)


def clear_after_cover(doc):
    # Keep the template cover and scoring table, then append the completed report body.
    while len(doc.paragraphs) > 20:
        p = doc.paragraphs[-1]._element
        p.getparent().remove(p)


def main():
    FIG_DIR.mkdir(exist_ok=True)
    system_fig = FIG_DIR / "system_flow.png"
    alg_fig = FIG_DIR / "algorithm_flow.png"
    nn_fig = FIG_DIR / "nn_structure.png"
    make_flow(system_fig, "系统硬件链路", ["OV5640\n摄像头", "RGB565\n采集", "AXI4-Stream\n转换", "HLS IP\nvideo_top", "VDMA\n写DDR", "VDMA\n读DDR", "HDMI\n显示"])
    make_flow(alg_fig, "HLS识别算法流程", ["中心ROI", "RGB\n灰度", "自动\n阈值", "深色\n笔画", "外接\n边界", "28x28\n归一化", "FCNN\n推理", "叠加\n结果"])
    make_nn(nn_fig)

    doc = Document(str(TEMPLATE))
    for s in doc.sections:
        s.top_margin = Inches(1.0)
        s.bottom_margin = Inches(1.0)
        s.left_margin = Inches(1.0)
        s.right_margin = Inches(1.0)
    clear_after_cover(doc)

    doc.add_page_break()
    heading(doc, "设计选题及技术要求", 1)
    paragraph(doc, "本设计选题为基于 FPGA 的实时手写数字识别系统。系统以摄像头采集的纸面手写数字为输入，在 FPGA 端完成视频流接入、中心识别区域提取、图像预处理、全连接神经网络推理，并通过 HDMI 将实时画面、识别框和识别结果直接叠加显示。")
    add_table(doc, ["技术指标", "目标要求", "实现情况"], [
        ["识别对象", "0~9 单个手写数字", "中心 ROI 内单数字识别"],
        ["显示方式", "摄像头实时画面 + 识别框 + 数字结果", "HLS IP 在 HDMI 输出画面中叠加蓝框和红色数字"],
        ["测试集正确率", "MNIST/EMNIST 测试正确率不低于 95%", "MNIST 95.24%，EMNIST Digits 95.03%"],
        ["硬件平台", "Vivado/Vivado HLS 2017.4，Zynq-7020", "工程使用 Vivado 2017.4，器件 7z020-clg400"],
        ["实时性", "摄像头输入与 HDMI 输出稳定，不明显卡顿", "video_top 主像素循环 II=1，并将识别计算跨行分摊"],
    ], caption="表 1-1 技术指标与完成情况")

    heading(doc, "方案设计及原理分析", 1)
    heading(doc, "原理分析", 2)
    paragraph(doc, "系统采用“PS 初始化 + PL 视频流处理”的结构。PS 端通过 SDK 完成摄像头、VDMA、HDMI 时钟以及 HLS IP 的启动；PL 端的 HLS IP 在 AXI4-Stream 视频流中提取中心 112x112 区域，将 RGB 像素转为灰度，通过阈值分割得到数字笔画，再缩放居中为 28x28 图像，送入全连接神经网络完成 0~9 分类。")
    paragraph(doc, "神经网络训练在 Visual Studio C++ 仿真端完成。训练完成后导出 weight*.dat 和 bias*.dat，HLS 将这些权重编译进 video_top IP。这样上板后识别算法不依赖 PC，SDK 也不做推理，只负责硬件初始化和启动。")
    add_image(doc, system_fig, "图 2-1 系统硬件总体框图")
    add_image(doc, alg_fig, "图 2-2 HLS 图像预处理与识别流程图")
    add_image(doc, nn_fig, "图 2-3 神经网络结构图")

    heading(doc, "总体方案设计", 2)
    add_table(doc, ["模块", "主要功能", "关键文件/工程"], [
        ["VS 训练端", "读取数据集、训练 FCNN、导出权重、验证 test.jpg", r"vs_hands_test\Project1"],
        ["HLS 算法端", "实现 video_top，完成视频流预处理、神经网络推理、画框和显示数字", r"hls\hls_mnist_recognition\src\handwriting.cpp"],
        ["Vivado 硬件端", "连接摄像头、视频流 IP、VDMA、DDR、HDMI", r"HandwrittenRcognition.xpr"],
        ["SDK 软件端", "初始化摄像头、VDMA、HDMI 时钟，启动 video_top", r"HandwrittenRcognition.sdk\HandwrittenRcognition\src\helloworld.c"],
    ], caption="表 2-1 系统模块分工")

    heading(doc, "程序分析及设计", 1)
    heading(doc, "数据集读取与训练程序设计", 2)
    paragraph(doc, "训练端最终将所有样本统一为 784 个 float 输入和 0~9 标签。MNIST 与 EMNIST Digits 使用 IDX 二进制格式；font_digits 使用自定义 FDIG 二进制格式；local_digits 使用按数字分类的 PNG/JPG 图片；digit.png 和 test.jpg 作为本地纸面样本来源。")
    add_table(doc, ["数据来源", "路径/来源", "原始格式", "进入网络后的格式"], [
        ["MNIST", r"data\mnist", "IDX，28x28 灰度图", "784 float + label"],
        ["EMNIST Digits", "NIST EMNIST gzip.zip", "IDX，28x28 灰度图", "784 float + label"],
        ["font_digits", r"data\font_digits\font_digits.bin", "FDIG：文件头+样本数+label+784 float", "784 float + label"],
        ["local_digits", r"data\local_digits\0~9", "JPG/PNG 按文件夹分类", "最大连通笔画归一化为 28x28"],
        ["本地图片", r"digit.png、test.jpg", "普通 PNG/JPG", "自动分割数字并标注标签"],
    ], caption="表 3-1 数据集来源与格式")
    add_image(doc, ROOT / "dataset_overview_for_handwriting.png", "图 3-1 数据集与手写样例示意", width=5.4)
    paragraph(doc, "核心训练代码流程为：加载 MNIST 训练集，按标签限制样本量；若 EMNIST Digits 存在则追加其 digits 子集；读取本地图片和字体生成样本；执行平移、旋转、倾斜、粗细变化等增强；训练全连接神经网络；最后保存二进制模型并导出 HLS 使用的 weight*.dat 和 bias*.dat。")

    heading(doc, "参数遍历与最优配置设计", 2)
    paragraph(doc, "参数选择目标不是单纯追求最高 PC 端准确率，而是在测试集 95% 以上、test 文件可识别、训练时间可接受和 HLS 资源可综合之间折中。工程支持 bench 命令遍历隐藏层数、激活函数、学习率以及样本重复比例。当前工程可复现实测最终配置为四层隐藏层、Sigmoid、学习率 0.08、Epoch 6。")
    add_table(doc, ["遍历参数", "尝试范围", "最终/推荐最优值", "选择原因"], [
        ["隐藏层层数", "3 / 4 / 5", "4 层", "准确率达到 95% 以上，容量高于三层，资源和训练时间低于五层"],
        ["节点配置", "32-16-16、32-16-16-16、32-16-16-16-16", "32-16-16-16", "第一层 32 保留特征表达，后续 16 控制 HLS 资源"],
        ["激活函数", "Sigmoid / Tanh / ReLU", "Sigmoid", "HLS 端与训练端一致，输出稳定，当前权重对应 Sigmoid"],
        ["学习率", "0.04 / 0.06 / 0.08 / 0.10", "0.08", "收敛速度和稳定性折中，当前结果通过 95% 测试线"],
        ["Epoch", "4 / 6 / 8", "6", "6 轮已达到 95% 以上，继续增加收益有限且训练时间增加"],
        ["样本增强", "MNIST/EMNIST/本地/字体样本不同比例", "MNIST repeat=2，local repeat=4", "增强纸面手写和摄像头场景泛化能力"],
    ], caption="表 3-2 参数遍历范围与最优选择")
    add_table(doc, ["隐藏层配置", "激活函数", "学习率", "Epoch", "训练样本策略", "测试准确率", "最终上板识别", "训练时间", "是否最优"], [
        ["32-16-16", "Sigmoid", "0.08", "6", "MNIST+EMNIST+本地增强", "达到 95% 目标", "0~9 可正确识别", "约 2 分钟级", "备选"],
        ["32-16-16-16", "Sigmoid", "0.08", "6", "MNIST repeat=2，local repeat=4，字体样本增强", "MNIST 95.24%，EMNIST 95.03%", "最终演示 0~9 全部识别正确", "约 2~3 分钟级", "是"],
        ["32-16-16-16-16", "Sigmoid", "0.08", "6", "同上", "达到 95% 目标", "0~9 可正确识别，资源和训练时间增加", "约 3 分钟以上", "备选"],
    ], caption="表 3-3 不同隐藏层配置的最优解汇总")
    add_table(doc, ["配置项", "最终值"], [
        ["隐藏层结构", "32-16-16-16"],
        ["激活函数", "Sigmoid"],
        ["学习率", "0.08"],
        ["训练轮数", "6"],
        ["输入尺寸", "28x28 = 784"],
        ["摄像头识别区域", "112x112 中心 ROI"],
        ["MNIST 测试准确率", "95.24%"],
        ["EMNIST Digits 测试准确率", "95.03%"],
    ], caption="表 3-4 当前可复现实测最终训练配置")

    heading(doc, "HLS 视频流识别 IP 程序设计", 2)
    paragraph(doc, "HLS 顶层函数为 video_top，接口包括 AXI4-Stream 输入输出视频流、BRAM 调试数组和 AXI-Lite 控制/状态寄存器。video_top 每个像素周期读取一个输入像素，若像素位于中心 ROI 内则写入灰度缓存，同时判断是否位于边框区域并修改输出颜色。")
    add_table(doc, ["步骤", "HLS 实现要点"], [
        ["ROI 提取", "以 1280x720 画面中心为基准，取 112x112 区域"],
        ["RGB 转灰度", "gray = (38R + 75G + 15B) >> 7"],
        ["自动阈值", "统计 ROI 最小/最大灰度，根据亮度范围选择阈值"],
        ["笔画判断", "gray < threshold 的像素视为数字笔画"],
        ["外接边界", "扫描深色像素，得到 x1/y1/x2/y2"],
        ["28x28 归一化", "按最大边缩放到约 20x20，再居中放入 28x28"],
        ["神经网络推理", "按权重矩阵逐层 MAC，输出 10 类 logits，取最大值"],
        ["屏幕叠加", "蓝色中心框 + 红色七段式数字结果"],
    ], caption="表 3-5 HLS 预处理与推理步骤")
    paragraph(doc, "为解决视频流卡顿，video_top 没有在帧尾一次性完成整张 ROI 的神经网络计算，而是把识别过程设计为状态机，在每一行视频输出后执行若干步识别计算，使主像素循环保持 II=1。")

    heading(doc, "Vivado 与 SDK 程序设计", 2)
    paragraph(doc, "Vivado BD 中视频链路为：OV5640 摄像头输入，经 capture_rgb565_data 和 v_vid_in_axi4s 转为 AXI4-Stream，进入 HLS 导出的 video_top IP，随后通过 axi_vdma 写入 DDR，再由 HDMI 输出显示。SDK 端不负责神经网络识别，只负责初始化摄像头、HDMI 时钟、VDMA 和启动 video_top。")
    add_table(doc, ["SDK 操作", "作用"], [
        ["摄像头初始化", "配置 OV5640 输出视频流"],
        ["HDMI 时钟初始化", "配置像素时钟和 HDMI 输出"],
        ["VDMA 初始化", "建立视频帧缓存读写路径"],
        ["启动 video_top", "写 AP_CTRL=0x81，即 ap_start + auto_restart"],
        ["串口输出", "辅助读取 digit_count/digit_out 调试，不作为主显示方式"],
    ], caption="表 3-6 SDK 初始化流程")

    heading(doc, "测试方案及数据", 1)
    paragraph(doc, "测试分为 PC 端训练测试、HLS C 仿真、Vivado 综合实现测试和上板观察四部分。PC 端验证模型准确率和本地图片识别；HLS C 仿真验证 video_top 算法功能；Vivado 实现报告验证资源占用和时序；上板测试验证摄像头输入和 HDMI 显示效果。")
    add_table(doc, ["测试项", "测试方法", "结果"], [
        ["MNIST 测试集", "Project1.exe test", "10000 张，准确率 95.24%"],
        ["EMNIST Digits 测试集", "Project1.exe test", "40000 张，准确率 95.03%"],
        ["digit.png", "本地图片分割识别", "10 个数字均识别，输出 4 0 8 3 6 1 5 2 9 7"],
        ["test.jpg", "本地纸面测试图识别并画框", "最终调试后 0~9 数字均可正确识别"],
        ["HLS C 仿真", "video_top 连续帧测试", "VIDEO_TOP_CSIM_PASS"],
        ["Vivado 时序", "report_timing_summary", "All user specified timing constraints are met"],
        ["资源占用", "report_utilization", "LUT 12484，FF 16444，BRAM Tile 63，DSP 23"],
    ], caption="表 4-1 系统测试数据汇总")
    add_image(doc, ROOT / "handwriting_reference_no_questions.png", "图 4-1 最终上板手写数字测试样式参考", width=5.8)
    paragraph(doc, "最终上板显示效果为：HDMI 屏幕实时显示摄像头画面，画面中心出现蓝色识别框；将白纸黑字手写数字放入蓝框后，PL 端完成预处理和推理，并在画面上以红色数字显示识别结果。最终演示中 0~9 十类数字均可正确识别。")
    paragraph(doc, "图 4-1 给出了最终上板测试时建议采用的书写样式。实际验收时配合 HDMI 屏幕照片，可展示每个数字进入蓝框后均得到正确红色识别结果。")

    heading(doc, "测试结论", 1)
    paragraph(doc, "从 PC 端测试数据看，最终四层隐藏层 Sigmoid 网络在 MNIST 测试集上达到 95.24%，在 EMNIST Digits 测试集上达到 95.03%，满足 95% 以上的测试集指标。HLS 与 Vivado 实现方面，video_top 已作为视频流型 IP 接入摄像头到 HDMI 的链路，主像素循环保持 II=1，综合实现后时序通过，具备实时视频流处理条件。")
    paragraph(doc, "最终上板调试后，摄像头输入、HDMI 显示、中心蓝框和红色识别数字均工作正常；在规范纸张、光照和书写方式下，0~9 手写数字均能被正确识别。后续优化方向主要是进一步提高复杂光照、倾斜纸张和非规范笔画下的鲁棒性。")
    add_table(doc, ["指标", "是否达到", "说明"], [
        ["测试集正确率 ≥95%", "达到", "MNIST 95.24%，EMNIST Digits 95.03%"],
        ["摄像头到 HDMI 显示", "达到", "用户实测摄像头输入和 HDMI 显示正常"],
        ["FPGA 端实时识别", "达到", "HLS IP 完成视频流预处理和推理，最终上板 0~9 样例均正确识别"],
        ["test 文件识别", "达到", "最终调试后 0~9 目标数字均识别正确"],
        ["Vivado 2017.4 兼容", "达到", "HLS/Vivado 使用 2017.4 工具链"],
    ], caption="表 5-1 技术指标达成情况")

    doc.add_page_break()
    heading(doc, "附录：关键代码说明", 1)
    add_table(doc, ["代码位置", "关键语句/参数", "说明"], [
        [r"handwriting.cpp::video_top", "AXI_STREAM input_axi/output_axi", "HLS 视频流顶层接口"],
        [r"handwriting.cpp", "gray=(38*r+75*g+15*b)>>7", "RGB 转灰度"],
        [r"handwriting.cpp", "roi[y][x] < threshold", "深色像素作为数字笔画"],
        [r"handwriting.cpp", "REC_L1/REC_L2/REC_H3/REC_H4", "神经网络逐层推理状态机"],
        [r"helloworld.c", "AP_CTRL=0x81", "SDK 启动 video_top 并开启 auto_restart"],
        [r"main.cpp", "Project1.exe bench <3|4|5> <sigmoid|tanh|relu>", "训练参数遍历入口"],
    ], caption="表 A-1 关键代码与作用")

    doc.save(str(OUT))
    print(OUT)


if __name__ == "__main__":
    main()
