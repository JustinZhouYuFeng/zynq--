from pathlib import Path
import re

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor


ROOT = Path(r"D:\Download\expreience\hls_test")
SRC = ROOT / "手写数字识别FPGA实验报告_最终版_无问号图.docx"
OUT = ROOT / "手写数字识别FPGA实验报告_格式整理终版.docx"
BOARD = ROOT / "report_figures" / "board_demo_combined.jpg"

BLACK = RGBColor(0, 0, 0)


def rfonts(run, east="宋体", ascii_font="Times New Roman"):
    run.font.name = ascii_font
    rpr = run._element.get_or_add_rPr()
    rf = rpr.rFonts
    if rf is None:
        rf = OxmlElement("w:rFonts")
        rpr.append(rf)
    rf.set(qn("w:eastAsia"), east)
    rf.set(qn("w:ascii"), ascii_font)
    rf.set(qn("w:hAnsi"), ascii_font)
    rf.set(qn("w:cs"), ascii_font)
    run.font.color.rgb = BLACK


def is_english_only(text):
    return bool(text.strip()) and not re.search(r"[\u4e00-\u9fff]", text)


def set_para_format(p, before=0, after=0, line=1.0, first=False):
    p.paragraph_format.space_before = Pt(before)
    p.paragraph_format.space_after = Pt(after)
    p.paragraph_format.line_spacing = line
    p.paragraph_format.first_line_indent = Inches(0.28) if first else None
    p.paragraph_format.keep_with_next = False
    p.paragraph_format.keep_together = False
    # Remove numbering if present.
    ppr = p._p.get_or_add_pPr()
    for num in ppr.xpath("./w:numPr"):
        ppr.remove(num)


def set_table_borders(table):
    tbl_pr = table._tbl.tblPr
    borders = tbl_pr.first_child_found_in("w:tblBorders")
    if borders is None:
        borders = OxmlElement("w:tblBorders")
        tbl_pr.append(borders)
    for edge in ["top", "left", "bottom", "right", "insideH", "insideV"]:
        tag = "w:" + edge
        el = borders.find(qn(tag))
        if el is None:
            el = OxmlElement(tag)
            borders.append(el)
        el.set(qn("w:val"), "single")
        el.set(qn("w:sz"), "8")
        el.set(qn("w:space"), "0")
        el.set(qn("w:color"), "000000")


def clear_headers_footers(doc):
    for section in doc.sections:
        for part in [section.header, section.footer, section.first_page_header, section.first_page_footer]:
            for p in part.paragraphs:
                p.text = ""


def remove_bad_image_paragraphs(doc):
    # Remove remaining old sample overview figures/captions if present; keep the clean no-question figure.
    bad_captions = {"图：训练集规模、样本来源与抽样展示总览"}
    remove = set()
    for i, p in enumerate(doc.paragraphs):
        if p.text.strip() in bad_captions:
            remove.add(i)
            if i > 0:
                remove.add(i - 1)
    for i in sorted(remove, reverse=True):
        el = doc.paragraphs[i]._element
        el.getparent().remove(el)


def add_board_demo(doc):
    doc.add_page_break()
    h = doc.add_paragraph()
    h.alignment = WD_ALIGN_PARAGRAPH.LEFT
    r = h.add_run("实物上板测试效果")
    r.bold = True
    r.font.size = Pt(22)  # 二号
    rfonts(r, east="黑体")
    set_para_format(h)

    p = doc.add_paragraph()
    run = p.add_run(
        "图中可见摄像头实时采集纸面手写数字，HDMI 屏幕显示蓝色识别框，框内数字由 FPGA 端视频流 IP 完成预处理与神经网络推理后给出红色识别结果。"
    )
    run.font.size = Pt(10.5)
    rfonts(run, east="宋体")
    set_para_format(p, first=True)

    pic_p = doc.add_paragraph()
    pic_p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    rr = pic_p.add_run()
    rr.add_picture(str(BOARD), width=Inches(6.0))
    rfonts(rr)
    set_para_format(pic_p)

    cap = doc.add_paragraph()
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cr = cap.add_run("图 4-2 实物上板测试效果")
    cr.font.size = Pt(10.5)
    rfonts(cr, east="宋体")
    set_para_format(cap)


def main():
    doc = Document(str(SRC))
    clear_headers_footers(doc)
    remove_bad_image_paragraphs(doc)

    for section in doc.sections:
        section.top_margin = Inches(1)
        section.bottom_margin = Inches(1)
        section.left_margin = Inches(1)
        section.right_margin = Inches(1)

    for i, p in enumerate(doc.paragraphs):
        text = p.text.strip()
        first = bool(text) and not text.startswith(("图", "表")) and i > 20 and len(text) > 30
        set_para_format(p, before=0, after=0, line=1.0, first=first)
        for run in p.runs:
            # Main title / cover title heuristics.
            if text in {"信号与信息处理创新实践实验报告"}:
                run.font.size = Pt(22)  # 二号
                run.bold = True
                rfonts(run, east="黑体")
            elif text and (text.endswith("分析") or text.endswith("设计") or text.endswith("数据") or text.endswith("结论") or text.startswith("附录") or text.startswith("工程全面")) and len(text) < 25:
                run.font.size = Pt(14)  # 四号
                run.bold = True
                rfonts(run, east="黑体")
            elif text.startswith(("图", "表")):
                run.font.size = Pt(10.5)
                run.bold = False
                rfonts(run, east="宋体")
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            else:
                run.font.size = Pt(10.5)  # 五号
                rfonts(run, east="宋体")
            if is_english_only(run.text):
                rfonts(run, east="Times New Roman", ascii_font="Times New Roman")

    for table in doc.tables:
        table.alignment = WD_TABLE_ALIGNMENT.CENTER
        set_table_borders(table)
        for row in table.rows:
            for cell in row.cells:
                cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
                for p in cell.paragraphs:
                    set_para_format(p, before=0, after=0, line=1.0, first=False)
                    for run in p.runs:
                        run.font.size = Pt(10.5)
                        rfonts(run, east="宋体")

    add_board_demo(doc)

    # Final all-black sweep.
    for p in doc.paragraphs:
        for run in p.runs:
            run.font.color.rgb = BLACK
    for table in doc.tables:
        for row in table.rows:
            for cell in row.cells:
                for p in cell.paragraphs:
                    for run in p.runs:
                        run.font.color.rgb = BLACK

    doc.save(str(OUT))
    print(OUT)


if __name__ == "__main__":
    main()
