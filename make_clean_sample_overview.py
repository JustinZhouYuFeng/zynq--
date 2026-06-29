from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from docx import Document
from docx.shared import RGBColor
from docx.oxml.ns import qn
from docx.oxml import OxmlElement


ROOT = Path(r"D:\Download\expreience\hls_test")
DOCX = ROOT / "手写数字识别FPGA实验报告_最终版.docx"
FIG = ROOT / "report_figures" / "sample_overview_clean_no_questions.png"


def font(size):
    for p in [r"C:\Windows\Fonts\arial.ttf", r"C:\Windows\Fonts\calibri.ttf"]:
        if Path(p).exists():
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def paste_rgba_on_white(src, max_size):
    rgba = Image.open(src).convert("RGBA")
    bg = Image.new("RGBA", rgba.size, (255, 255, 255, 255))
    bg.alpha_composite(rgba)
    crop = bg.convert("RGB")
    crop.thumbnail(max_size, Image.Resampling.LANCZOS)
    return crop


def make_fig():
    img = Image.new("RGB", (1500, 960), "white")
    d = ImageDraw.Draw(img)
    f_title = font(40)
    f_h = font(25)
    f = font(21)
    f_small = font(18)
    black = (25, 25, 25)
    blue = (48, 112, 224)
    gray = (70, 70, 70)

    d.text((32, 26), "Training / Test Sample Overview", fill=black, font=f_title)
    d.text((32, 78), "Actual training scale: MNIST 60k + EMNIST 240k + font_digits 25,193 + local samples + augmentation = 446,660 samples.", fill=gray, font=f)
    d.text((32, 106), "The images below are only visual examples, not the full training set.", fill=gray, font=f)

    d.text((32, 145), "HLS video test inputs 0-9", fill=black, font=f_h)
    hls = ROOT / "hls" / "hls_mnist_recognition"
    sx, sy, cell_w = 32, 185, 137
    for digit in range(10):
        p = hls / f"{digit}.png"
        im = Image.open(p).convert("RGB")
        # crop around the centered digit for a compact preview
        gray_img = im.convert("L")
        bbox = gray_img.point(lambda v: 255 - v).getbbox()
        if bbox:
            crop = im.crop(bbox)
        else:
            crop = im
        crop.thumbnail((85, 85), Image.Resampling.LANCZOS)
        x = sx + digit * cell_w
        d.rectangle((x, sy, x + 112, sy + 112), outline=(200, 200, 200), width=1, fill="white")
        img.paste(crop, (x + (112 - crop.width) // 2, sy + (90 - crop.height) // 2))
        d.text((x + 50, sy + 91), str(digit), fill=black, font=f_small)

    d.text((32, 340), "Local digit 9 samples: 80 shown out of 794", fill=black, font=f_h)
    files = sorted((ROOT / "vs_hands_test" / "Project1" / "data" / "local_digits" / "9").glob("*.png"))[:80]
    nx, ny = 32, 390
    for i, p in enumerate(files):
        im = Image.open(p).convert("L")
        if sum(im.getdata()) / (im.width * im.height) < 128:
            im = Image.eval(im, lambda v: 255 - v)
        im = im.resize((34, 34), Image.Resampling.NEAREST).convert("RGB")
        x = nx + (i % 20) * 72
        y = ny + (i // 20) * 58
        d.rectangle((x, y, x + 50, y + 50), outline=(220, 220, 220), width=1, fill="white")
        img.paste(im, (x + 8, y + 8))

    d.text((32, 680), "Public datasets and generated samples are used for training; local images only reinforce the final paper-writing style.", fill=gray, font=f)
    d.text((32, 715), "Final checks: MNIST 95.61%, EMNIST Digits 95.59%, local_digits 830/830, handwritten_digits_export 40/40, VIDEO_TOP_CSIM_PASS.", fill=black, font=f)
    d.text((32, 900), "Writing target: black digit, light background, centered, one digit per sample, thick enough stroke, clear margin.", fill=gray, font=f)

    FIG.parent.mkdir(exist_ok=True)
    img.save(FIG)


def set_black(run):
    run.font.color.rgb = RGBColor(0, 0, 0)
    if run.font.name is None:
        run.font.name = "宋体"
    run._element.rPr.rFonts.set(qn("w:eastAsia"), run.font.name or "宋体")


def replace_picture_after_caption(doc, caption_text, new_image):
    for i, p in enumerate(doc.paragraphs):
        if p.text.strip() == caption_text and i > 0:
            prev = doc.paragraphs[i - 1]
            # Replace the previous paragraph with a new drawing paragraph.
            parent = prev._element.getparent()
            idx = parent.index(prev._element)
            parent.remove(prev._element)
            new_p = OxmlElement("w:p")
            parent.insert(idx, new_p)
            from docx.text.paragraph import Paragraph
            para = Paragraph(new_p, prev._parent)
            r = para.add_run()
            r.add_picture(str(new_image), width=docx_inches(6.3))
            set_black(r)
            return True
    return False


def docx_inches(v):
    from docx.shared import Inches
    return Inches(v)


def update_doc():
    doc = Document(str(DOCX))
    ok = replace_picture_after_caption(doc, "图 3-1 训练集规模、样本来源与抽样展示总览", FIG)
    if not ok:
        raise RuntimeError("caption not found")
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
    make_fig()
    update_doc()
    print(FIG)
    print(DOCX)
