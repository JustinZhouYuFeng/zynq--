from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from docx import Document
from docx.shared import RGBColor, Inches
from docx.oxml.ns import qn


ROOT = Path(r"D:\Download\expreience\hls_test")
DOCX = ROOT / "手写数字识别FPGA实验报告_最终版.docx"
FIG = ROOT / "report_figures" / "dataset_rich_overview_final.png"


def font(size):
    for p in [r"C:\Windows\Fonts\msyh.ttc", r"C:\Windows\Fonts\simsun.ttc", r"C:\Windows\Fonts\simhei.ttf"]:
        if Path(p).exists():
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def make_overview():
    FIG.parent.mkdir(exist_ok=True)
    img = Image.new("RGB", (1500, 980), "white")
    d = ImageDraw.Draw(img)
    f_title = font(42)
    f_h = font(28)
    f = font(23)
    f_small = font(19)
    blue = (36, 96, 200)
    red = (210, 0, 0)
    black = (0, 0, 0)
    gray = (245, 247, 250)

    d.text((40, 28), "训练集规模与样本来源总览", fill=black, font=f_title)
    d.text((40, 82), "下方图片只是抽样展示；实际训练不是每类 4 张，而是公开数据集 + 字体生成集 + 本地样本 + 增强样本共同训练。", fill=black, font=f)

    cards = [
        ("MNIST", "训练 60,000\n测试 10,000\n28x28 IDX 灰度", "基础数字识别"),
        ("EMNIST Digits", "训练 240,000\n测试 40,000\n28x28 IDX 灰度", "国外手写风格扩展"),
        ("font_digits", "25,193 个\n10 类均衡\nFDIG: label+784 float", "字体与笔画形态补充"),
        ("local_digits", "当前 830 张\n9 类 794 张\n0~8 每类 4 张", "本地纸面/图例强化"),
        ("增强后训练", "最终 446,660 条\n平移/旋转/剪切/粗细\nrepeat 强化", "实际进入训练循环"),
    ]
    x0, y0, w, h, gap = 40, 140, 270, 175, 18
    for i, (name, count, role) in enumerate(cards):
        x = x0 + i * (w + gap)
        d.rounded_rectangle((x, y0, x + w, y0 + h), radius=10, outline=blue, width=3, fill=gray)
        d.text((x + 18, y0 + 15), name, fill=red if name == "增强后训练" else black, font=f_h)
        d.text((x + 18, y0 + 58), count, fill=black, font=f)
        d.text((x + 18, y0 + 135), role, fill=(60, 60, 60), font=f_small)

    d.text((40, 355), "0~9 黑色手写图例抽样（用于报告展示和本地风格强化，不代表训练集全部规模）", fill=black, font=f_h)
    export = ROOT / "handwritten_digits_export"
    cell_w, cell_h = 135, 135
    sx, sy = 40, 410
    for digit in range(10):
        p = export / str(digit) / f"{digit}_1.png"
        rgba = Image.open(p).convert("RGBA")
        bg = Image.new("RGBA", rgba.size, (255, 255, 255, 255))
        bg.alpha_composite(rgba)
        crop = bg.convert("RGB")
        crop.thumbnail((80, 80), Image.Resampling.LANCZOS)
        x = sx + digit * cell_w
        d.rectangle((x, sy, x + 105, sy + 105), outline=(210, 210, 210), width=1, fill="white")
        d.text((x + 7, sy + 5), str(digit), fill=red, font=f)
        d.bitmap if False else None
        img.paste(crop, (x + (105 - crop.width) // 2, sy + 25 + (70 - crop.height) // 2))

    d.text((40, 575), "本地数字 9 样本抽样（实际 794 张，下面仅显示 80 张）", fill=black, font=f_h)
    nine_files = sorted((ROOT / "vs_hands_test" / "Project1" / "data" / "local_digits" / "9").glob("*.png"))[:80]
    nx, ny = 40, 625
    for i, p in enumerate(nine_files):
        im = Image.open(p).convert("L")
        # Most local 9 samples are white strokes on black background; invert for readable white-page preview.
        if sum(im.getdata()) / (im.width * im.height) < 128:
            im = Image.eval(im, lambda v: 255 - v)
        im = im.resize((34, 34), Image.Resampling.NEAREST).convert("RGB")
        x = nx + (i % 20) * 70
        y = ny + (i // 20) * 58
        d.rectangle((x, y, x + 48, y + 48), outline=(220, 220, 220), fill="white")
        img.paste(im, (x + 7, y + 7))

    d.text((40, 890), "最终验证：MNIST 95.61%，EMNIST Digits 95.59%；local_digits 830/830，handwritten_digits_export 40/40，digit.png/test.jpg 全部识别正确。", fill=black, font=f)
    img.save(FIG)


def set_black(run):
    run.font.color.rgb = RGBColor(0, 0, 0)
    if run.font.name is None:
        run.font.name = "宋体"
    run._element.rPr.rFonts.set(qn("w:eastAsia"), run.font.name or "宋体")


def replace_text(paragraph, text):
    paragraph.text = text
    for run in paragraph.runs:
        set_black(run)


def update_doc():
    doc = Document(str(DOCX))
    replacements = {
        "样本集方面，公开数据集提供大规模、均衡的数字识别基础；字体生成样本补充了不同笔画形态；本地手写样本用于贴近最终纸面演示环境。当前 local_digits 中共有 830 张本地/图例强化样本，其中数字 9 为 794 张，其余 0~8 每类 4 张；训练程序会对其进行多种几何与笔画增强，并通过 LOCAL_REPEAT、LOCAL_NINE_REPEAT 等参数提高该类场景权重。因此报告中将“本地手写强化样本”和“0~9 书写参考图”分开描述，保证数据来源准确。":
        "样本集方面，训练主干并不是少量图例，而是由公开大规模数据、本地字体生成数据、本地纸面样本和增强样本共同构成。MNIST 提供 60,000 张训练图和 10,000 张测试图，EMNIST Digits 提供 240,000 张训练图和 40,000 张测试图，font_digits 提供 25,193 个 10 类均衡样本。local_digits 当前为 830 张本地/图例强化样本，其中数字 9 为 794 张，其余 0~8 每类 4 张；训练程序再对这些样本进行平移、旋转、剪切、粗细变化和 repeat 强化，最终进入训练循环的优化样本数为 446,660 条。报告中的 0~9 图例只作为抽样展示和书写规范说明，不代表训练集全部规模。"
    }
    for p in doc.paragraphs:
        if p.text in replacements:
            replace_text(p, replacements[p.text])
    for table in doc.tables:
        for row in table.rows:
            for cell in row.cells:
                if cell.text == "当前实存 830 张；数字 9 为 794 张，0~8 每类 4 张":
                    cell.text = "原始本地/图例 830 张；训练时配合增强和 repeat，参与最终训练样本总量达到 446,660 条"
                if cell.text == "报告图例、书写规范和最终演示风格参考；验证结果 40/40 正确":
                    cell.text = "抽样展示和书写规范参考，不代表训练集全部规模；验证结果 40/40 正确"
                for p in cell.paragraphs:
                    for run in p.runs:
                        set_black(run)

    # Append the richer overview image near the end so it is visible even if old figures remain earlier.
    doc.add_paragraph()
    p = doc.add_paragraph()
    r = p.add_run()
    r.add_picture(str(FIG), width=Inches(6.3))
    set_black(r)
    cap = doc.add_paragraph("图：训练集规模、样本来源与抽样展示总览")
    for run in cap.runs:
        set_black(run)
    cap.alignment = 1

    for p in doc.paragraphs:
        for run in p.runs:
            set_black(run)
    doc.save(str(DOCX))


if __name__ == "__main__":
    make_overview()
    update_doc()
    print(FIG)
    print(DOCX)
