from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from docx import Document
from docx.shared import Inches, RGBColor
from docx.oxml.ns import qn


ROOT = Path(r"D:\Download\expreience\hls_test")
DOCX = ROOT / "手写数字识别FPGA实验报告_最终版.docx"
FIG = ROOT / "report_figures" / "dataset_rich_overview_final_v2.png"


def get_font(size):
    for p in [r"C:\Windows\Fonts\msyh.ttc", r"C:\Windows\Fonts\simhei.ttf", r"C:\Windows\Fonts\simsun.ttc"]:
        if Path(p).exists():
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def draw_multiline(d, xy, lines, font, fill=(0, 0, 0), step=32):
    x, y = xy
    for line in lines:
        d.text((x, y), line, fill=fill, font=font)
        y += step


def make_figure():
    img = Image.new("RGB", (1600, 1120), "white")
    d = ImageDraw.Draw(img)
    f_title = get_font(42)
    f_sub = get_font(25)
    f_h = get_font(27)
    f = get_font(22)
    f_small = get_font(18)
    blue = (36, 96, 200)
    red = (210, 0, 0)
    gray = (247, 249, 252)

    d.text((44, 34), "训练集规模与样本来源总览", fill=(0, 0, 0), font=f_title)
    d.text((44, 92), "图片区域只是抽样展示；实际训练集由公开数据、字体生成样本、本地样本和增强样本共同构成。", fill=(0, 0, 0), font=f_sub)

    cards = [
        ("MNIST", ["训练 60,000 张", "测试 10,000 张", "28x28 IDX 灰度"], "基础数字识别"),
        ("EMNIST Digits", ["训练 240,000 张", "测试 40,000 张", "28x28 IDX 灰度"], "国外手写风格扩展"),
        ("font_digits", ["25,193 个样本", "10 类基本均衡", "label + 784 float"], "字体和笔画形态补充"),
        ("local_digits", ["当前 830 张", "数字 9 为 794 张", "0~8 每类 4 张"], "本地纸面/图例强化"),
        ("增强后训练", ["最终 446,660 条", "平移/旋转/剪切", "粗细变化 + repeat"], "实际进入训练循环"),
    ]
    x0, y0, w, h, gap = 44, 150, 292, 200, 18
    for i, (name, lines, role) in enumerate(cards):
        x = x0 + i * (w + gap)
        d.rounded_rectangle((x, y0, x + w, y0 + h), radius=10, outline=blue, width=3, fill=gray)
        d.text((x + 18, y0 + 16), name, fill=red if name == "增强后训练" else (0, 0, 0), font=f_h)
        draw_multiline(d, (x + 18, y0 + 62), lines, f, step=30)
        d.text((x + 18, y0 + 165), role, fill=(70, 70, 70), font=f_small)

    d.text((44, 405), "0~9 黑色手写图例抽样（用于报告展示和本地风格强化，不代表训练集全部规模）", fill=(0, 0, 0), font=f_h)
    export = ROOT / "handwritten_digits_export"
    sx, sy, cell_w = 44, 462, 145
    for digit in range(10):
        p = export / str(digit) / f"{digit}_1.png"
        if digit == 2:
            p = export / "2" / "2_4.png"
        if digit == 9:
            p = export / "9" / "9_3.png"
        rgba = Image.open(p).convert("RGBA")
        bg = Image.new("RGBA", rgba.size, (255, 255, 255, 255))
        bg.alpha_composite(rgba)
        crop = bg.convert("RGB")
        crop.thumbnail((86, 86), Image.Resampling.LANCZOS)
        x = sx + digit * cell_w
        d.rectangle((x, sy, x + 112, sy + 112), outline=(210, 210, 210), width=1, fill="white")
        d.text((x + 8, sy + 5), str(digit), fill=red, font=f)
        img.paste(crop, (x + (112 - crop.width) // 2, sy + 24 + (78 - crop.height) // 2))

    d.text((44, 645), "本地数字 9 样本抽样（实际 794 张，下面仅显示 80 张）", fill=(0, 0, 0), font=f_h)
    files = sorted((ROOT / "vs_hands_test" / "Project1" / "data" / "local_digits" / "9").glob("*.png"))[:80]
    nx, ny = 44, 698
    for i, p in enumerate(files):
        im = Image.open(p).convert("L")
        if sum(im.getdata()) / (im.width * im.height) < 128:
            im = Image.eval(im, lambda v: 255 - v)
        im = im.resize((34, 34), Image.Resampling.NEAREST).convert("RGB")
        x = nx + (i % 20) * 74
        y = ny + (i // 20) * 58
        d.rectangle((x, y, x + 50, y + 50), outline=(220, 220, 220), fill="white")
        img.paste(im, (x + 8, y + 8))

    draw_multiline(
        d,
        (44, 955),
        [
            "最终验证：MNIST 95.61%，EMNIST Digits 95.59%；local_digits 830/830，handwritten_digits_export 40/40。",
            "digit.png、test.jpg 均全部识别正确；Vivado HLS 2017.4 视频 C 仿真 VIDEO_TOP_CSIM_PASS。"
        ],
        f,
        fill=(0, 0, 0),
        step=34,
    )
    FIG.parent.mkdir(exist_ok=True)
    img.save(FIG)


def set_black(run):
    run.font.color.rgb = RGBColor(0, 0, 0)
    if run.font.name is None:
        run.font.name = "宋体"
    run._element.rPr.rFonts.set(qn("w:eastAsia"), run.font.name or "宋体")


def remove_paragraph(paragraph):
    el = paragraph._element
    el.getparent().remove(el)


def update_doc():
    doc = Document(str(DOCX))

    # Remove the old weak dataset figure/caption and the duplicate appended overview, then insert the improved one.
    remove_indices = set()
    for i, p in enumerate(doc.paragraphs):
        if p.text.strip() in {"图 3-1 数据集与手写样例示意", "图：训练集规模、样本来源与抽样展示总览"}:
            remove_indices.add(i)
            if i > 0:
                remove_indices.add(i - 1)
    for i in sorted(remove_indices, reverse=True):
        remove_paragraph(doc.paragraphs[i])

    insert_after = None
    for p in doc.paragraphs:
        if p.text.strip().startswith("核心训练代码流程为"):
            insert_after = p
            break
    if insert_after is None:
        insert_after = doc.paragraphs[-1]

    new_p = doc.add_paragraph()
    r = new_p.add_run()
    r.add_picture(str(FIG), width=Inches(6.45))
    set_black(r)
    insert_after._p.addnext(new_p._p)

    cap = doc.add_paragraph("图 3-1 训练集规模、样本来源与抽样展示总览")
    for run in cap.runs:
        set_black(run)
    cap.alignment = 1
    new_p._p.addnext(cap._p)

    for p in doc.paragraphs:
        for run in p.runs:
            set_black(run)
    for table in doc.tables:
        for row in table.rows:
            for cell in row.cells:
                for p in cell.paragraphs:
                    for run in p.runs:
                        set_black(run)
    doc.save(str(DOCX))


if __name__ == "__main__":
    make_figure()
    update_doc()
    print(FIG)
    print(DOCX)
