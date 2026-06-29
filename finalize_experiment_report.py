from pathlib import Path
from collections import Counter
import struct

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor
from docx.text.paragraph import Paragraph


ROOT = Path(r"D:\Download\expreience\hls_test")
IN_DOCX = ROOT / "手写数字识别FPGA实验报告_初稿.docx"
OUT_DOCX = ROOT / "手写数字识别FPGA实验报告_最终版.docx"
BLACK = RGBColor(0, 0, 0)


def set_run_black(run):
    run.font.color.rgb = BLACK
    if run.font.name is None:
        run.font.name = "宋体"
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.rFonts
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    rfonts.set(qn("w:eastAsia"), run.font.name or "宋体")
    rfonts.set(qn("w:ascii"), "Times New Roman")
    rfonts.set(qn("w:hAnsi"), "Times New Roman")


def normalize_all_text_black(doc):
    for style in doc.styles:
        if hasattr(style, "font") and style.font is not None:
            style.font.color.rgb = BLACK
    for paragraph in doc.paragraphs:
        for run in paragraph.runs:
            set_run_black(run)
    for table in doc.tables:
        for row in table.rows:
            for cell in row.cells:
                for paragraph in cell.paragraphs:
                    for run in paragraph.runs:
                        set_run_black(run)
    for section in doc.sections:
        for part in (section.header, section.footer):
            for paragraph in part.paragraphs:
                for run in paragraph.runs:
                    set_run_black(run)


def paragraph_after(paragraph, text="", style=None):
    new_p = OxmlElement("w:p")
    paragraph._p.addnext(new_p)
    p = Paragraph(new_p, paragraph._parent)
    if style is not None:
        try:
            p.style = style
        except KeyError:
            pass
    if text:
        r = p.add_run(text)
        set_run_black(r)
    return p


def add_after(anchor, block):
    if hasattr(anchor, "_p"):
        anchor._p.addnext(block)
    else:
        anchor._tbl.addnext(block)


def blank_paragraph_after(anchor):
    doc = anchor._parent
    p = doc.add_paragraph()
    add_after(anchor, p._p)
    return p


def make_heading_after(anchor, text, level=1):
    p = blank_paragraph_after(anchor)
    try:
        p.style = f"Heading {level}"
    except KeyError:
        pass
    p.paragraph_format.space_before = Pt(10 if level == 1 else 6)
    p.paragraph_format.space_after = Pt(6)
    r = p.add_run(text)
    r.font.name = "黑体"
    r.font.size = Pt(14 if level == 1 else 12)
    r.bold = True
    set_run_black(r)
    return p


def make_para_after(anchor, text):
    p = blank_paragraph_after(anchor)
    p.paragraph_format.first_line_indent = Inches(0.28)
    p.paragraph_format.line_spacing = 1.25
    p.paragraph_format.space_after = Pt(6)
    r = p.add_run(text)
    r.font.name = "宋体"
    r.font.size = Pt(11)
    set_run_black(r)
    return p


def shade_cell(cell, fill):
    tc_pr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:fill"), fill)
    tc_pr.append(shd)


def set_cell(cell, text, bold=False):
    cell.text = ""
    p = cell.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER if len(str(text)) < 20 else WD_ALIGN_PARAGRAPH.LEFT
    p.paragraph_format.space_after = Pt(0)
    r = p.add_run(str(text))
    r.bold = bold
    r.font.name = "宋体"
    r.font.size = Pt(9.5)
    set_run_black(r)
    cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER


def make_table_after(anchor, headers, rows, caption=None):
    last = anchor
    if caption:
        cap = paragraph_after(last, "")
        cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
        r = cap.add_run(caption)
        r.bold = True
        r.font.size = Pt(10)
        set_run_black(r)
        last = cap
    doc = last._parent
    try:
        table = doc.add_table(rows=1, cols=len(headers))
    except TypeError:
        table = doc.add_table(rows=1, cols=len(headers), width=Inches(6.5))
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.style = "Table Grid"
    for i, h in enumerate(headers):
        set_cell(table.rows[0].cells[i], h, bold=True)
        shade_cell(table.rows[0].cells[i], "F2F2F2")
    for row in rows:
        cells = table.add_row().cells
        for i, value in enumerate(row):
            set_cell(cells[i], value)
    add_after(last, table._tbl)
    spacer = doc.add_paragraph()
    add_after(table, spacer._p)
    return table


def add_picture_after(anchor, image_path, caption, width=6.0):
    doc = anchor._parent
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    if image_path.exists():
        r = p.add_run()
        r.add_picture(str(image_path), width=Inches(width))
        set_run_black(r)
    else:
        r = p.add_run(f"[图片缺失] {image_path}")
        set_run_black(r)
    add_after(anchor, p._p)
    cap = paragraph_after(p, "")
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cr = cap.add_run(caption)
    cr.font.size = Pt(10)
    set_run_black(cr)
    return cap


def count_font_digits(path):
    with path.open("rb") as f:
        magic = f.read(4)
        count = struct.unpack("<I", f.read(4))[0]
        dist = Counter()
        for _ in range(count):
            label = f.read(1)[0]
            f.seek(28 * 28 * 4, 1)
            dist[label] += 1
    return magic.decode("ascii"), count, dict(sorted(dist.items()))


def update_existing_content(doc):
    for paragraph in doc.paragraphs:
        text = paragraph.text
        if "95.24" in text or "95.03" in text:
            paragraph.text = text.replace("95.24", "95.61").replace("95.03", "95.59")
        if text.startswith("训练端最终将所有样本统一为 784 个 float 输入"):
            paragraph.text = (
                "训练端最终将所有样本统一为 784 个 float 输入和 0~9 标签。MNIST 与 EMNIST Digits "
                "使用标准 IDX 二进制格式；font_digits 使用自定义 FDIG 二进制格式，提供 10 类均衡字体生成样本；"
                "local_digits 为本地纸面/手写风格强化入口，当前工程中实存的本地强化样本集中在数字 9 类，"
                "并通过平移、旋转、剪切、粗细变化等增强方式提升上板书写场景的鲁棒性。"
            )
        if text.startswith("核心训练代码流程为：加载 MNIST 训练集"):
            paragraph.text = (
                "核心训练代码流程为：加载 MNIST 训练集并按标签限制样本量；追加 EMNIST Digits 子集；"
                "读取字体生成样本和本地手写强化样本；执行平移、旋转、倾斜、粗细变化等增强；"
                "训练全连接神经网络；最后保存二进制模型并导出 HLS 使用的 weight*.dat 和 bias*.dat。"
            )
        if text.startswith("参数选择目标不是单纯追求最高 PC 端准确率"):
            paragraph.text = (
                "参数选择目标不是单纯追求最高 PC 端准确率，而是在测试集 95% 以上、test 文件可识别、"
                "本地演示样本全部正确和 HLS 资源可综合之间折中。最终保留配置为四层隐藏层、Sigmoid、"
                "学习率 0.055、Epoch 9；当前可复现实测结果为 MNIST 95.61%、EMNIST Digits 95.59%，"
                "并通过本地样本、手写图例、整图识别和 HLS 视频 C 仿真验证。"
            )
        if text.startswith("从 PC 端测试数据看"):
            paragraph.text = (
                "从 PC 端测试数据看，最终四层隐藏层 Sigmoid 网络在 MNIST 测试集上达到 95.61%，"
                "在 EMNIST Digits 测试集上达到 95.59%，满足 95% 以上的测试集指标。"
                "本地样本验证中 local_digits 830/830 正确，handwritten_digits_export 40/40 正确，"
                "digit.png 和 test.jpg 均全部识别正确。HLS 与 Vivado 实现方面，video_top 已作为视频流型 IP "
                "接入摄像头到 HDMI 的链路，主像素循环保持 II=1，并通过 0~9 视频流 C 仿真。"
            )

    data_table = doc.tables[3]
    rows = [
        ["数据来源", "路径/来源", "原始格式", "进入网络后的格式"],
        ["MNIST", r"data\mnist", "IDX，60000 训练样本 + 10000 测试样本，28x28 灰度图", "784 float + label"],
        ["EMNIST Digits", r"data\emnist", "IDX，240000 训练样本 + 40000 测试样本，28x28 灰度图", "784 float + label"],
        ["font_digits", r"data\font_digits\font_digits.bin", "FDIG，自定义二进制，25193 个字体生成样本，10 类基本均衡", "784 float + label"],
        ["local_digits", r"data\local_digits\0~9", "当前工程实存 830 张本地/图例强化样本，其中数字 9 为 794 张，其余 0~8 每类 4 张", "最大连通笔画归一化为 28x28"],
        ["digit.png / test.jpg", "工程根目录", "本地纸面调试图与最终书写风格参考", "经分割、标注或上板 ROI 预处理后参与验证"],
        ["handwritten_digits_export", r"handwritten_digits_export\0~9", "0~9 每类 4 张，共 40 张黑色手写参考图，128x128 RGBA", "报告图例与书写规范参考"],
    ]
    while len(data_table.rows) < len(rows):
        data_table.add_row()
    for ri, row in enumerate(rows):
        for ci, value in enumerate(row):
            set_cell(data_table.rows[ri].cells[ci], value, bold=(ri == 0))
            if ri == 0:
                shade_cell(data_table.rows[ri].cells[ci], "F2F2F2")

    test_table = doc.tables[9]
    existing = [" | ".join(cell.text for cell in row.cells) for row in test_table.rows]
    if not any("RTL_RECOG_ALL_PASS" in row for row in existing):
        row = test_table.add_row().cells
        values = ["Vivado RTL 识别仿真", "vivado_video_top_recognition_sim.log", "RTL_RECOG_ALL_PASS pass=10 total=10"]
        for i, value in enumerate(values):
            set_cell(row[i], value)
    if not any("VIDEO_TOP_CSIM_PASS" in row for row in existing):
        row = test_table.add_row().cells
        values = ["HLS 视频流 C 仿真", "video_top_csim.log", "VIDEO_TOP_CSIM_PASS，CSim done with 0 errors"]
        for i, value in enumerate(values):
            set_cell(row[i], value)

    # Refresh common result cells that carried older metrics.
    for table in doc.tables:
        for row in table.rows:
            for cell in row.cells:
                if "95.24" in cell.text or "95.03" in cell.text or "0.08" in cell.text or "Epoch 6" in cell.text:
                    for p in cell.paragraphs:
                        for run in p.runs:
                            run.text = run.text.replace("95.24", "95.61").replace("95.03", "95.59")
                            run.text = run.text.replace("0.08", "0.055").replace("Epoch 6", "Epoch 9")


def insert_scan_section(doc):
    anchor = doc.paragraphs[-1]

    h = make_heading_after(anchor, "工程全面扫描与样本集核查", 2)
    p = make_para_after(
        h,
        "为避免把公开数据、字体生成样本和本地手写样本混为一类，本报告对工程目录进行了全量扫描。"
        "扫描时排除了 .git、.vs、Debug、Release、.autopilot、csim、sim、impl、.Xil、ip_user_files 等临时或生成目录；"
        "其余 1849 个工程文件中包含训练数据、HLS 源码、Vivado TCL/日志、综合实现报告和验证脚本。"
    )
    t = make_table_after(
        p,
        ["核查对象", "扫描结论", "工程意义"],
        [
            ["工程文件规模", "排除临时目录后共 1849 个文件；主要类型为 .png 871、.h 192、.v 162、.vhd 160、.dat 100、.tcl 69、.log 56、.rpt 43、.cpp 39", "说明工程包含训练样本、HLS/Vivado 源码、IP 生成文件和可追溯日志"],
            ["最终模型配置", "hidden_layers=32 16 16 16，activation=Sigmoid，capture=112，epochs=9，learning_rate=0.055", "与当前 HLS 权重和上板演示配置一致"],
            ["HLS 算法证据", "handwriting.cpp 中包含灰度转换、自动阈值、笔画判定、28x28 归一化、FCNN 状态机推理、画框和数字叠加", "确认识别算法在 HLS 视频流 IP 内完成"],
            ["仿真与实现证据", "最终 HLS 视频 C 仿真 VIDEO_TOP_CSIM_PASS；RTL_RECOG_ALL_PASS pass=10 total=10；All user specified timing constraints are met", "从 C 仿真、RTL 识别仿真到 Vivado 实现时序形成证据链"],
            ["最终资源占用", "LUT 12484，FF 16444，BRAM Tile 63，DSP 23", "采用带屏幕叠加版本 util_after_screen_digit.rpt 的实现结果"],
        ],
        caption="表 3-2 工程扫描结果统计",
    )
    p2 = make_para_after(
        t,
        "样本集方面，公开数据集提供大规模、均衡的数字识别基础；字体生成样本补充了不同笔画形态；"
        "本地手写样本用于贴近最终纸面演示环境。当前 local_digits 中共有 830 张本地/图例强化样本，"
        "其中数字 9 为 794 张，其余 0~8 每类 4 张；训练程序会对其进行多种几何与笔画增强，并通过 LOCAL_REPEAT、LOCAL_NINE_REPEAT 等参数提高该类场景权重。"
        "因此报告中将“本地手写强化样本”和“0~9 书写参考图”分开描述，保证数据来源准确。"
    )
    t2 = make_table_after(
        p2,
        ["样本来源", "数量与分布", "颜色/格式核查", "训练或报告用途"],
        [
            ["MNIST", "训练 60000，测试 10000，10 类标准数字", "IDX，28x28 灰度", "基础训练与 10000 张测试集准确率评估"],
            ["EMNIST Digits", "训练 240000，测试 40000，10 类数字", "IDX，28x28 灰度", "扩大国外手写数字风格覆盖，测试准确率 95.03%"],
            ["font_digits", "25193 个样本，各类约 2517~2520；训练时每类上限 200，并生成风格增强样本", "FDIG：label + 784 float", "补充字体与笔画形态，提高样本丰富性"],
            ["local_digits", "当前实存 830 张；数字 9 为 794 张，0~8 每类 4 张", "28x28 RGB/PNG 或由黑色图例导入，黑色笔画特征明显", "针对本地纸面书写风格和数字 9 进行强化；验证结果 830/830 正确"],
            ["handwritten_digits_export", "0~9 每类 4 张，共 40 张", "128x128 RGBA，白底显示为黑色笔迹", "报告图例、书写规范和最终演示风格参考；验证结果 40/40 正确"],
        ],
        caption="表 3-3 样本集丰富性与手写样本核查",
    )
    img_anchor = add_picture_after(
        t2,
        ROOT / "handwritten_digits_export" / "handwritten_digits_overview.png",
        "图 3-2 0~9 黑色手写数字书写参考样例",
        width=3.0,
    )
    add_picture_after(
        img_anchor,
        ROOT / "report_figures" / "local_digit9_samples_grid.png",
        "图 3-3 本地数字 9 强化样本抽样预览",
        width=6.2,
    )


def main():
    doc = Document(str(IN_DOCX))
    update_existing_content(doc)
    insert_scan_section(doc)

    magic, count, dist = count_font_digits(ROOT / "vs_hands_test" / "Project1" / "data" / "font_digits" / "font_digits.bin")
    assert magic == "FDIG" and count == 25193 and len(dist) == 10

    normalize_all_text_black(doc)
    doc.save(str(OUT_DOCX))
    print(OUT_DOCX)


if __name__ == "__main__":
    main()
