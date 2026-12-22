#include "formimagebase.h"
#include <cmath>
QDir* FormImageBase::recentDir;

FormImageBase::FormImageBase(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setFocus();
    setFocusPolicy(Qt::ClickFocus);
    setAcceptDrops(true);
}

FormImageBase::~FormImageBase()
{

}


void FormImageBase::open()
{


    QStringList picturesLocations;
    if(recentDir == NULL ) picturesLocations = QStandardPaths::standardLocations(QStandardPaths::PicturesLocation);
    else  picturesLocations << recentDir->absolutePath();


    QFileDialog dialog(this,
                       tr("Open File"),
                       picturesLocations.isEmpty() ? QDir::currentPath() : picturesLocations.first(),
                       tr("All Images (*.png *.jpg  *.tga *.jpeg *.bmp  *.tif);;"
                          "Images (*.png);;"
                          "Images (*.jpg);;"
                          "Images (*.tga);;"
                          "Images (*.jpeg);;"
                          "Images (*.bmp);;"
                          "Images (*.tif);;"
                          "All files (*.*)"));
    dialog.setAcceptMode(QFileDialog::AcceptOpen);

    while (dialog.exec() == QDialog::Accepted && !loadFile(dialog.selectedFiles().first())) {}
}


void FormImageBase::saveFileToDir(const QString &dir){

    QString fullFileName = dir + "/" +
                           imageName + PostfixNames::getPostfix(imageProp.imageType)
                           + PostfixNames::outputFormat;
    saveFile(fullFileName);
}

// ---------------------------------------------------------------------------
// Export helpers: size and bit depth come from the "Save settings" panel.
// ---------------------------------------------------------------------------

// Bilinear resample that wraps around the edges, so tileable textures stay
// seamless. T is the channel type: uchar for 8-bit, quint16 for 16-bit images
// (4 channels per pixel in both cases).
template<typename T>
static void bilinearWrap(const QImage& src, QImage& dst){
    const int sw = src.width(), sh = src.height();
    const int dw = dst.width(), dh = dst.height();
    for(int y = 0; y < dh; y++){
        float fy = (y + 0.5f) * sh / dh - 0.5f;
        int   y0 = (int)std::floor(fy);
        float ty = fy - y0;
        int   ya = ((y0 % sh) + sh) % sh, yb = (ya + 1) % sh;
        const T* ra = (const T*)src.constScanLine(ya);
        const T* rb = (const T*)src.constScanLine(yb);
        T* out = (T*)dst.scanLine(y);
        for(int x = 0; x < dw; x++){
            float fx = (x + 0.5f) * sw / dw - 0.5f;
            int   x0 = (int)std::floor(fx);
            float tx = fx - x0;
            int   xa = ((x0 % sw) + sw) % sw, xb = (xa + 1) % sw;
            for(int c = 0; c < 4; c++){
                float top = (1 - tx) * ra[4*xa + c] + tx * ra[4*xb + c];
                float bot = (1 - tx) * rb[4*xa + c] + tx * rb[4*xb + c];
                out[4*x + c] = (T)((1 - ty) * top + ty * bot + 0.5f);
            }
        }
    }
}

// Resize to the export size (0 = keep that side). Enlarging uses plain
// bilinear filtering; shrinking uses Qt's smooth (area-averaging) filter.
static QImage scaleForExport(const QImage& in){
    int w = PostfixNames::outputWidth  > 0 ? PostfixNames::outputWidth  : in.width();
    int h = PostfixNames::outputHeight > 0 ? PostfixNames::outputHeight : in.height();
    if(w == in.width() && h == in.height()) return in;
    if(w < in.width() || h < in.height())
        return in.scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    bool b16 = in.depth() == 64;
    QImage src = in.convertToFormat(b16 ? QImage::Format_RGBX64 : QImage::Format_ARGB32);
    QImage dst(w, h, src.format());
    if(b16) bilinearWrap<quint16>(src, dst);
    else    bilinearWrap<uchar>  (src, dst);
    return dst;
}

// Single-channel 16-bit copy (red channel) for height maps.
static QImage toGrayscale16(const QImage& rgbx64){
    QImage gray(rgbx64.width(), rgbx64.height(), QImage::Format_Grayscale16);
    for(int y = 0; y < rgbx64.height(); y++){
        const quint16* in = (const quint16*)rgbx64.constScanLine(y);
        quint16* out = (quint16*)gray.scanLine(y);
        for(int x = 0; x < rgbx64.width(); x++) out[x] = in[4*x];
    }
    return gray;
}

void FormImageBase::saveImageToDir(const QString &dir,QImage& sourceImage){
    // packed images (e.g. height in the alpha channel) stay 8-bit
    QImage image = scaleForExport(sourceImage);

    QString fullFileName = dir + "/" +
                           imageName + PostfixNames::getPostfix(imageProp.imageType)
                           + PostfixNames::outputFormat;

    qDebug() << "<FormImageProp> save image:" << fullFileName;
    QFileInfo fileInfo(fullFileName);
    (*recentDir).setPath(fileInfo.absolutePath());

    if( PostfixNames::outputFormat.compare(".tga") == 0){
        TargaImage tgaImage;
        tgaImage.write(image,fullFileName);
    }else
        image.save(fullFileName);
}

void FormImageBase::setImageName(QString name){
    imageName = name;
}
QString FormImageBase::getImageName(){
    return imageName;
}

void  FormImageBase::setImageType(TextureTypes imageType){
     imageProp.imageType = imageType;
}

void FormImageBase::save(){


    QStringList picturesLocations;
    if(recentDir == NULL ) picturesLocations = QStandardPaths::standardLocations(QStandardPaths::PicturesLocation);
    else{
         QFileInfo fileInfo(recentDir->absolutePath());
         QString fullFileName = fileInfo.absolutePath()+ "/" +
                                imageName + PostfixNames::getPostfix(imageProp.imageType)
                                + PostfixNames::outputFormat;
         picturesLocations << fullFileName;
         qDebug() << "<FormImageProp>:: Saving to file:" << fullFileName;
    }


    QFileDialog dialog(this,
                       tr("Save current image to file"),
                       picturesLocations.isEmpty() ? QDir::currentPath() : picturesLocations.first(),
                       tr("All images (*.png *.jpg  *.tga *.jpeg *.bmp *.tif);;All files (*.*)"));
    dialog.setDirectory(recentDir->absolutePath());
    dialog.setAcceptMode(QFileDialog::AcceptSave);


    while (dialog.exec() == QDialog::Accepted && !saveFile(dialog.selectedFiles().first())) {}

}

bool FormImageBase::saveFile(const QString &fileName){
    qDebug() << Q_FUNC_INFO << "image:" << fileName;

    QFileInfo fileInfo(fileName);
    (*recentDir).setPath(fileInfo.absolutePath());
    bool bTga = PostfixNames::outputFormat.compare(".tga") == 0 || fileInfo.suffix().compare("tga", Qt::CaseInsensitive) == 0;
    bool bPng = fileInfo.suffix().compare("png", Qt::CaseInsensitive) == 0;
    // 16 bits per channel only for PNG; other formats are saved with 8 bits
    bool b16  = PostfixNames::outputBitDepth == 16 && bPng && !bTga;

    image = imageProp.getImage();   // kept as before: the form's image member holds the last saved output
    QImage out = scaleForExport(b16 ? imageProp.getImage16() : image);
    if(b16 && imageProp.imageType == HEIGHT_TEXTURE) out = toGrayscale16(out);

    if( bTga ){
        TargaImage tgaImage;
        tgaImage.write(out,fileName);
    }else{
        out.save(fileName);
    }

    return true;
}

void FormImageBase::dropEvent(QDropEvent *event)
{

    QList<QUrl> droppedUrls = event->mimeData()->urls();
    int i = 0;
    QString localPath = droppedUrls[i].toLocalFile();
    QFileInfo fileInfo(localPath);

    loadFile(fileInfo.absoluteFilePath());

    event->acceptProposedAction();

}

void FormImageBase::dragEnterEvent(QDragEnterEvent *event)
{
    if(event->mimeData()->hasText() || event->mimeData()->hasImage()) {
        event->acceptProposedAction();
    }
}


// ----------------------------------------------------------------
// Key events
// ----------------------------------------------------------------
void FormImageBase::keyPressEvent(QKeyEvent *event){



    if (event->type() == QEvent::KeyPress){



        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
        int keyInt = keyEvent->key();
        Qt::Key key = static_cast<Qt::Key>(keyInt);
        if(key == Qt::Key_unknown){
            qDebug() << "Unknown key from a macro probably";
            return;
        }

        // check for a combination of user clicks
        Qt::KeyboardModifiers modifiers = keyEvent->modifiers();


        if(modifiers & Qt::ShiftModifier)
            keyInt += Qt::SHIFT;
        if(modifiers & Qt::ControlModifier)
            keyInt += Qt::CTRL;
        if(modifiers & Qt::AltModifier)
            keyInt += Qt::ALT;
        if(modifiers & Qt::MetaModifier)
            keyInt += Qt::META;

        QString keySequenceName = QKeySequence(keyInt).toString(QKeySequence::NativeText);

        if(keySequenceName.compare("Ctrl+V",Qt::CaseInsensitive) == 0){

            const QClipboard *clipboard = QApplication::clipboard();
            const QMimeData *mimeData = clipboard->mimeData();

            if (mimeData->hasImage()) {
                qDebug() << "<FormImageProp> Image :"+
                            PostfixNames::getTextureName(imageProp.imageType)+
                            " loaded from clipboard.";
                QPixmap pixmap = qvariant_cast<QPixmap>(mimeData->imageData());
                QImage image = pixmap.toImage();
                pasteImageFromClipboard(image);

            }
        } // end of Ctrl + V (paste From clipboard)


        if(keySequenceName.compare("Ctrl+C",Qt::CaseInsensitive) == 0){
            qDebug() << "<FormImageProp> Image :"+
                        PostfixNames::getTextureName(imageProp.imageType)+
                        " copied to clipboard.";

            QApplication::processEvents();
            image = imageProp.getImage();
            QApplication::clipboard()->setImage(image,QClipboard::Clipboard);


        } // end of Ctrl + C (copy To clipboard)

    }// end of


}
