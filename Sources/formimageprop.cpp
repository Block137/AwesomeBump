#include "formimageprop.h"
#include "ui_formimageprop.h"


bool FormImageProp::bLoading = false;

FormImageProp::FormImageProp(QMainWindow *parent, QGLWidget* qlW_ptr) :
    FormImageBase(parent),
    ui(new Ui::FormImageProp)
{
    ui->setupUi(this);

    ui->widgetProperty->setParts(QtnPropertyWidgetPartsDescriptionPanel);
    ui->widgetProperty->setPropertySet(imageProp.properties);

    ui->widgetProperty->layout()->setMargin(0);
    ui->widgetProperty->layout()->setSpacing(0);

    connect(imageProp.properties,SIGNAL(propertyDidChange(const QtnPropertyBase*,const QtnPropertyBase*,QtnPropertyChangeReason)),
                        this,SLOT(propertyChanged(const QtnPropertyBase*,const QtnPropertyBase*,QtnPropertyChangeReason)));

//    connect(imageProp.properties,SIGNAL(propertyDidFinishEditing()),this,SLOT(propertyFinishedEditing()));

    QObject::connect(&imageProp.properties->BaseMapToOthers.Convert,
                     SIGNAL(click(const QtnPropertyButton*)), this,
                     SLOT(applyBaseConversion(const QtnPropertyButton*)));

    QObject::connect(&imageProp.properties->NormalsMixer.PasteFromClipboard,
                     SIGNAL(click(const QtnPropertyButton*)), this,
                     SLOT(pasteNormalFromClipBoard(const QtnPropertyButton*)));


    QObject::connect(&imageProp.properties->BaseMapToOthers.MinColor,
                     SIGNAL(click( QtnPropertyABColor*)), this,
                     SLOT(pickColorFromImage( QtnPropertyABColor*)));

    QObject::connect(&imageProp.properties->BaseMapToOthers.MaxColor,
                     SIGNAL(click( QtnPropertyABColor*)), this,
                     SLOT(pickColorFromImage( QtnPropertyABColor*)));


    QObject::connect(&imageProp.properties->RMFilter.ColorFilter.PickColor,
                     SIGNAL(click( QtnPropertyABColor*)), this,
                     SLOT(pickColorFromImage( QtnPropertyABColor*)));


    ui->groupBoxConvertToHeightSettings->hide();
    bOpenNormalMapMixer   = false;

    imageProp.glWidget_ptr = qlW_ptr;
    
    connect(ui->pushButtonOpenImage,SIGNAL(released()),this,SLOT(open()));
    connect(ui->pushButtonSaveImage,SIGNAL(released()),this,SLOT(save()));
    connect(ui->pushButtonCopyToClipboard,SIGNAL(released()),this,SLOT(copyToClipboard()));
    connect(ui->pushButtonPasteFromClipboard,SIGNAL(released()),this,SLOT(pasteFromClipboard()));

    connect(ui->pushButtonRestoreSettings,SIGNAL(released()),this,SLOT(reloadImageSettings()));


    // height conversion buttons
    connect(ui->horizontalSliderConversionHNDepth   ,SIGNAL(sliderReleased()),this,SLOT(updateSlidersOnRelease()));
    connect(ui->pushButtonConverToNormal            ,SIGNAL(released()),this,SLOT(applyHeightToNormalConversion()));
    connect(ui->pushButtonShowDepthCalculator       ,SIGNAL(released()),this,SLOT(showHeightCalculatorDialog()));


    // normal convertion buttons and sliders
    connect(ui->horizontalSliderNormalToHeightNoiseLevel    ,SIGNAL(sliderReleased()),this,SLOT(updateSlidersOnRelease()));
    connect(ui->horizontalSliderNormalToHeightItersHuge     ,SIGNAL(sliderReleased()),this,SLOT(updateSlidersOnRelease()));
    connect(ui->horizontalSliderNormalToHeightItersVeryLarge,SIGNAL(sliderReleased()),this,SLOT(updateSlidersOnRelease()));
    connect(ui->horizontalSliderNormalToHeightItersLarge    ,SIGNAL(sliderReleased()),this,SLOT(updateSlidersOnRelease()));
    connect(ui->horizontalSliderNormalToHeightItersMedium   ,SIGNAL(sliderReleased()),this,SLOT(updateSlidersOnRelease()));
    connect(ui->horizontalSliderNormalToHeightItersSmall    ,SIGNAL(sliderReleased()),this,SLOT(updateSlidersOnRelease()));
    connect(ui->horizontalSliderNormalToHeightItersVerySmall,SIGNAL(sliderReleased()),this,SLOT(updateSlidersOnRelease()));

    // Replace each iteration count label with a spin box that accepts any count.
    spinBoxItersHuge      = setupIterationSpinBox(ui->horizontalSliderNormalToHeightItersHuge     , ui->label_48);
    spinBoxItersVeryLarge = setupIterationSpinBox(ui->horizontalSliderNormalToHeightItersVeryLarge, ui->label_19);
    spinBoxItersLarge     = setupIterationSpinBox(ui->horizontalSliderNormalToHeightItersLarge    , ui->label_39);
    spinBoxItersMedium    = setupIterationSpinBox(ui->horizontalSliderNormalToHeightItersMedium   , ui->label_44);
    spinBoxItersSmall     = setupIterationSpinBox(ui->horizontalSliderNormalToHeightItersSmall    , ui->label_45);
    spinBoxItersVerySmall = setupIterationSpinBox(ui->horizontalSliderNormalToHeightItersVerySmall, ui->label_46);

    // Max slope: caps the slope taken from each normal (height change per pixel).
    spinBoxMaxSlope = new QDoubleSpinBox(this);
    spinBoxMaxSlope->setRange(0.1, 1000.0);
    spinBoxMaxSlope->setDecimals(2);
    spinBoxMaxSlope->setSingleStep(0.25);
    spinBoxMaxSlope->setValue(3.0);
    spinBoxMaxSlope->setKeyboardTracking(false);
    spinBoxMaxSlope->setToolTip("Largest slope taken from a normal, as height change per pixel "
                                "(1 = 45 degrees, 3 = about 72, 6 = about 80). Lower it if a few "
                                "steep pixels, e.g. in UV padding, blow up the result. "
                                "Applied when the height is recalculated.");
    ui->gridLayout->addWidget(new QLabel("Max slope", this), 1, 0);
    ui->gridLayout->addWidget(spinBoxMaxSlope, 1, 1, 1, 2);
    connect(spinBoxMaxSlope, static_cast<void (QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, [this](double){ updateSlidersOnRelease(); });

    // Legacy slopes: AwesomeBump 5.1's conversion (raw normal X/Y, no Max slope).
    checkBoxLegacySlopes = new QCheckBox("Legacy slopes (5.1)", this);
    checkBoxLegacySlopes->setToolTip("Convert like AwesomeBump 5.1: use the normal's X and Y "
                                     "directly instead of the true slope. Steep surfaces come out "
                                     "flatter and Max slope is ignored. Useful for comparing. "
                                     "Applied when the height is recalculated.");
    ui->gridLayout->addWidget(checkBoxLegacySlopes, 2, 0, 1, 3);
    connect(checkBoxLegacySlopes, &QCheckBox::toggled, this, [this](bool on){
        spinBoxMaxSlope->setEnabled(!on);
        updateSlidersOnRelease();
    });

    connect(ui->pushButtonConvertToHeight,SIGNAL(released()),this,SLOT(applyNormalToHeightConversion()));
    connect(ui->pushButtonConvertOcclusionFromHN,SIGNAL(released()),this,SLOT(applyHeightNormalToOcclusionConversion()));


    // input image boxes
    connect(ui->comboBoxNormalInputImage,SIGNAL(activated(int)),this,SLOT(updateComboBoxes(int)));
    connect(ui->comboBoxSpecularInputImage,SIGNAL(activated(int)),this,SLOT(updateComboBoxes(int)));
    connect(ui->comboBoxOcclusionInputImage,SIGNAL(activated(int)),this,SLOT(updateComboBoxes(int)));
    connect(ui->comboBoxRoughnessInputImage,SIGNAL(activated(int)),this,SLOT(updateComboBoxes(int)));



    heightCalculator = new DialogHeightCalculator;

    setAcceptDrops(true);
    setMouseTracking(true);
    setFocus();
    setFocusPolicy(Qt::ClickFocus);

}


void FormImageProp::setupPopertiesGUI(){

    imageProp.properties->ImageType.setValue((imageProp.imageType));

//    ui->groupBoxConvertToHeightSettings->setVisible(false);
//    ui->groupBoxHN                 ->setVisible(false);
    ui->groupBoxNormalInputImage   ->setVisible(false);
    ui->groupBoxOcclusionInputImage->setVisible(false);
    ui->groupBoxRoughnessInputImage->setVisible(false);
    ui->groupBoxSpecularInputImage ->setVisible(false);
    ui->groupBoxNtoHConversion->setVisible(false);

    switch(imageProp.imageType){
        case(DIFFUSE_TEXTURE):
        imageProp.properties->Basic.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.GrayScale.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorComponents.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorHue.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->RemoveShading.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->EnableRemoveShading.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->ColorLevels.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->BaseMapToOthers.switchState(QtnPropertyStateInvisible,false);


        break;
        case(NORMAL_TEXTURE):
        imageProp.properties->Basic.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorComponents.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.NormalsStep.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->GrungeOnImage.BlendingMode.switchState(QtnPropertyStateInvisible,true);
        imageProp.properties->GrungeOnImage.ImageWeight.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->NormalsMixer.switchState(QtnPropertyStateInvisible,false);

        ui->groupBoxNormalInputImage   ->setVisible(true);

        break;
        case(SPECULAR_TEXTURE):
        imageProp.properties->Basic.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.GrayScale.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorComponents.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorHue.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->ColorLevels.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->SurfaceDetails.switchState(QtnPropertyStateInvisible,false);

        ui->groupBoxSpecularInputImage ->setVisible(true);


        break;
        case(HEIGHT_TEXTURE):
        imageProp.properties->Basic.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorComponents.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->ColorLevels.switchState(QtnPropertyStateInvisible,false);

        ui->groupBoxNtoHConversion->setVisible(true);
        break;
        case(OCCLUSION_TEXTURE):
        imageProp.properties->Basic.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorComponents.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->ColorLevels.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->AO.switchState(QtnPropertyStateInvisible,false);

        ui->groupBoxOcclusionInputImage->setVisible(true);
        break;
        case(ROUGHNESS_TEXTURE):
        imageProp.properties->Basic.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorComponents.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->ColorLevels.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->SurfaceDetails.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->RMFilter.switchState(QtnPropertyStateInvisible,false);

        ui->groupBoxRoughnessInputImage->setVisible(true);
        break;
        case(METALLIC_TEXTURE):
        imageProp.properties->Basic.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorComponents.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.GrayScale.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorHue.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->ColorLevels.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->SurfaceDetails.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->RMFilter.switchState(QtnPropertyStateInvisible,false);

        ui->groupBoxRoughnessInputImage->setVisible(true);
        break;
        case(MATERIAL_TEXTURE):
        break;
        case(GRUNGE_TEXTURE):
        imageProp.properties->Basic.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.GrayScale.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorComponents.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Basic.ColorHue.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->ColorLevels.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->SurfaceDetails.switchState(QtnPropertyStateInvisible,false);
        imageProp.properties->Grunge.switchState(QtnPropertyStateInvisible,false);


        break;
        default:
        break;
    }

}



void FormImageProp::propertyChanged(const QtnPropertyBase* changedProperty,
                                              const QtnPropertyBase* firedProperty,
                                             QtnPropertyChangeReason reason){

    if(bLoading) return;

    if (reason & QtnPropertyChangeReasonValue){
        // Grunge Load predefined pattern
        if(dynamic_cast<const QtnPropertyQString*>(changedProperty)
                == &imageProp.properties->Grunge.Patterns){
            loadPredefinedGrunge(imageProp.properties->Grunge.Patterns.value());
        }
        // Enable Grunge
        if(imageProp.properties->Grunge.OverallWeight.value() == 0){
            emit  toggleGrungeSettings(false);
        }else{
            emit  toggleGrungeSettings(true);
        }
        // Open Normal mixer
        if(dynamic_cast<const QtnPropertyQString*>(changedProperty) == &imageProp.properties->NormalsMixer.NormalImage){
            loadFile(imageProp.properties->NormalsMixer.NormalImage);
        }
        // Bool activated, enum changed
        if(dynamic_cast<const QtnPropertyBool*>(changedProperty)
                || dynamic_cast<const QtnPropertyEnum*>(changedProperty))
        {
            // Enable BaseMapToOthers Conversion Tool
            if( dynamic_cast<const QtnPropertyBool*>(changedProperty) ==
                    &imageProp.properties->BaseMapToOthers.EnableConversion){
                FBOImageProporties::bConversionBaseMap = imageProp.properties->BaseMapToOthers.EnableConversion;
            }
            // Enable BaseMapToOthers Conversion Tool Height Preview
            if( dynamic_cast<const QtnPropertyBool*>(changedProperty) ==
                    &imageProp.properties->BaseMapToOthers.EnableHeightPreview){
                FBOImageProporties::bConversionBaseMapShowHeightTexture = imageProp.properties->BaseMapToOthers.EnableHeightPreview;
            }
            emit imageChanged();
        }

//        // Pick min or max color from diffuse image
//        if(dynamic_cast<const QtnPropertyQString*>(changedProperty) == &imageProp.properties->BaseMapToOthers.MaxColor
//           || dynamic_cast<const QtnPropertyQString*>(changedProperty) == &imageProp.properties->BaseMapToOthers.MinColor ){
//            pickColorFromImage(changedProperty);
//        }
        emit imageChanged();
    }// end of if reason value

}



void FormImageProp::propertyFinishedEditing(){
    emit imageChanged();
}

void FormImageProp::applyBaseConversion(const QtnPropertyButton* button){
    emit conversionBaseConversionApplied();
}
void FormImageProp::pasteNormalFromClipBoard(const QtnPropertyButton*){
    emit pasteNormalFromClipBoard();
}


FormImageProp::~FormImageProp()
{
    qDebug() << "calling" << Q_FUNC_INFO;
    delete heightCalculator;    
    //delete imageProp.properties;
    delete ui;
}



bool FormImageProp::loadFile(const QString &fileName)
{
    QFileInfo fileInfo(fileName);
    QImage _image;
//    qDebug() << "Opening file: " << fileName;
    // Targa support added
    if(fileInfo.completeSuffix().compare("tga") == 0){
        TargaImage tgaImage;
        _image = tgaImage.read(fileName);
    }else{
        QImageReader loadedImage(fileName);
        _image = loadedImage.read();
    }

    if (_image.isNull()) {
        QMessageBox::information(this, QGuiApplication::applicationDisplayName(),
                                 tr("Cannot load %1.").arg(QDir::toNativeSeparators(fileName)));
        return false;
    }
    if(imageProp.properties->NormalsMixer.EnableMixer){
        qDebug() << "<FormImageProp> Open normal mixer image:" << fileName;

        imageProp.glWidget_ptr->makeCurrent();
        if(glIsTexture(imageProp.normalMixerInputTexId)) imageProp.glWidget_ptr->deleteTexture(imageProp.normalMixerInputTexId);
        imageProp.normalMixerInputTexId = imageProp.glWidget_ptr->bindTexture(_image,GL_TEXTURE_2D);        

        emit imageChanged();

    }else{
        qDebug() << "<FormImageProp> Open image:" << fileName;

        imageName = fileInfo.baseName();
        (*recentDir).setPath(fileName);
        image    = _image;
        imageProp.init(image);

        //emit imageChanged();
        emit imageLoaded(image.width(),image.height());
        if(imageProp.imageType == GRUNGE_TEXTURE)emit imageChanged();
    }
    return true;
}

void FormImageProp::pasteImageFromClipboard(QImage& _image){
    imageName = "clipboard_image";
    image     = _image;
    imageProp.init(image);
    emit imageLoaded(image.width(),image.height());
    if(imageProp.imageType == GRUNGE_TEXTURE)emit imageChanged();
}



void FormImageProp::setImage(QImage _image){
    image    = _image;
    if (imageProp.glWidget_ptr->isValid())
      imageProp.init(image);
    else
        qDebug() << Q_FUNC_INFO << "Invalid context.";
}


void FormImageProp::updateComboBoxes(int index=0){


    // input image case study
    switch(imageProp.imageType){
        case(NORMAL_TEXTURE):
        // select propper input image for normals
        ui->pushButtonConverToNormal->setEnabled(false);

        switch(ui->comboBoxNormalInputImage->currentIndex()){
            case(0):
                imageProp.inputImageType = INPUT_FROM_NORMAL_INPUT ;
                ui->pushButtonConverToNormal->setEnabled(true);
                break;
            case(1): imageProp.inputImageType = INPUT_FROM_HEIGHT_INPUT; break;
            case(2): imageProp.inputImageType = INPUT_FROM_HEIGHT_OUTPUT; break;
        }
        break;
         // end of case NORMAL
        case(SPECULAR_TEXTURE):
        // select propper input image for specular

        switch(ui->comboBoxSpecularInputImage->currentIndex()){
            case(0):
                imageProp.inputImageType = INPUT_FROM_SPECULAR_INPUT;
                break;
            case(1): imageProp.inputImageType = INPUT_FROM_DIFFUSE_INPUT; break;
            case(2): imageProp.inputImageType = INPUT_FROM_DIFFUSE_OUTPUT; break;
            case(3): imageProp.inputImageType = INPUT_FROM_HEIGHT_INPUT; break;
            case(4): imageProp.inputImageType = INPUT_FROM_HEIGHT_OUTPUT; break;
        }
        break;
         // end of case SPECULAR
        case(OCCLUSION_TEXTURE):
        // select propper input image for occlusion
        ui->pushButtonConvertOcclusionFromHN->setEnabled(false);
        switch(ui->comboBoxOcclusionInputImage->currentIndex()){
            case(0):
                imageProp.inputImageType = INPUT_FROM_OCCLUSION_INPUT;
                ui->pushButtonConvertOcclusionFromHN->setEnabled(true);
                break;
            case(1): imageProp.inputImageType = INPUT_FROM_HI_NI; break;
            case(2): imageProp.inputImageType = INPUT_FROM_HO_NO; break;
        }
        break;
         // end of case OCCLUSION
        case(ROUGHNESS_TEXTURE):
        // select propper input image for roughness

        switch(ui->comboBoxRoughnessInputImage->currentIndex()){
            case(0):
                imageProp.inputImageType = INPUT_FROM_ROUGHNESS_INPUT;
                break;
            case(1): imageProp.inputImageType = INPUT_FROM_DIFFUSE_INPUT;  break;
            case(2): imageProp.inputImageType = INPUT_FROM_DIFFUSE_OUTPUT; break;

        }
        break;
         // end of case ROUGHNESS
        case(METALLIC_TEXTURE):
        // select propper input image for roughness

        switch(ui->comboBoxRoughnessInputImage->currentIndex()){
            case(0):
                imageProp.inputImageType = INPUT_FROM_METALLIC_INPUT;
                break;
            case(1): imageProp.inputImageType = INPUT_FROM_DIFFUSE_INPUT;  break;
            case(2): imageProp.inputImageType = INPUT_FROM_DIFFUSE_OUTPUT; break;

        }
        break;
         // end of case Metallic
        case(HEIGHT_TEXTURE):
        // select propper input image for roughness
        break;
         // end of case Metallic
        default:break; // do nothing
    };


    emit imageChanged();
}

void FormImageProp::updateGuiSpinBoxesAndLabes(int){
    if(bLoading == true) return;

    ui->doubleSpinBoxConversionHNDepth  ->setValue(ui->horizontalSliderConversionHNDepth    ->value()/5.0);

    imageProp.conversionHNDepth         = ui->doubleSpinBoxConversionHNDepth->value();

    imageProp.properties->NormalHeightConv.NoiseLevel= ui->horizontalSliderNormalToHeightNoiseLevel     ->value();
    imageProp.properties->NormalHeightConv.Huge      = spinBoxItersHuge      ->value();
    imageProp.properties->NormalHeightConv.VeryLarge = spinBoxItersVeryLarge ->value();
    imageProp.properties->NormalHeightConv.Large     = spinBoxItersLarge     ->value();
    imageProp.properties->NormalHeightConv.Medium    = spinBoxItersMedium    ->value();
    imageProp.properties->NormalHeightConv.Small     = spinBoxItersSmall     ->value();
    imageProp.properties->NormalHeightConv.VerySmall = spinBoxItersVerySmall ->value();
    imageProp.properties->NormalHeightConv.MaxSlope  = spinBoxMaxSlope       ->value();
    imageProp.properties->NormalHeightConv.LegacySlopes = checkBoxLegacySlopes->isChecked();

}

QSpinBox* FormImageProp::setupIterationSpinBox(QSlider* slider, QLabel* valueLabel){
    QSpinBox* spin = new QSpinBox(this);
    spin->setRange(0, 1000000);
    spin->setValue(slider->value());
    // Only report a new value on Enter, focus loss or the arrow buttons,
    // not on every keystroke, so a recompute isn't started per digit.
    spin->setKeyboardTracking(false);
    spin->setToolTip(slider->toolTip() +
                     " The slider covers 0-" + QString::number(slider->maximum()) +
                     "; type any larger number here.");

    // Put the spin box where the value label was.
    QLayout* layout = valueLabel->parentWidget() ? valueLabel->parentWidget()->layout() : 0;
    if(layout && layout->replaceWidget(valueLabel, spin)){
        valueLabel->hide();
    }else{
        qDebug() << "FormImageProp: could not place iteration spin box for" << slider->objectName();
    }

    // Slider -> spin box. A slider pinned at its maximum must not overwrite a
    // larger value typed into the spin box. Signals are blocked so dragging
    // doesn't start a recompute; sliderReleased() does that, as before.
    connect(slider, &QSlider::valueChanged, spin, [slider, spin](int v){
        if(v == slider->maximum() && spin->value() > v) return;
        QSignalBlocker blocker(spin);
        spin->setValue(v);
    });

    // Spin box -> slider (clamped to its range), then recompute.
    connect(spin, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this,
            [this, slider](int v){
        {
            QSignalBlocker blocker(slider);
            slider->setValue(qMin(v, slider->maximum()));
        }
        updateSlidersOnRelease();
    });

    return spin;
}

void FormImageProp::updateSlidersOnRelease(){
    if(bLoading == true) return;
    updateGuiSpinBoxesAndLabes(0);
    emit imageChanged();
}



void FormImageProp::applyHeightToNormalConversion(){
    emit conversionHeightToNormalApplied();
}
void FormImageProp::applyNormalToHeightConversion(){
    emit conversionNormalToHeightApplied();
}

void FormImageProp::applyBaseConversionConversion(){
    emit conversionBaseConversionApplied();
}

void FormImageProp::applyHeightNormalToOcclusionConversion(){
    emit conversionHeightNormalToOcclusionApplied();
}


void FormImageProp::showHeightCalculatorDialog(){

     //heightCalculator->setImageSize(imageProp.ref_fbo->width(),imageProp.ref_fbo->height());
     heightCalculator->setImageSize(imageProp.fbo->width(),imageProp.fbo->height());
     unsigned int result = heightCalculator->exec();
     if(result == QDialog::Accepted){
        ui->horizontalSliderConversionHNDepth->setValue(heightCalculator->getDepthInPixels()*5);
        updateSlidersOnRelease();
        qDebug() << "Height map::Depth calculated:" << heightCalculator->getDepthInPixels();
     }
}

void FormImageProp::pickColorFromImage( QtnPropertyABColor* property){
    // Some customizations here
    emit pickImageColor(property);    
}


void FormImageProp::pasteNormalFromClipBoard(){
    const QClipboard *clipboard = QApplication::clipboard();
    const QMimeData *mimeData = clipboard->mimeData();

    if (mimeData->hasImage()) {
        qDebug() << "<FormImageProp> Normal image :"+
                    PostfixNames::getTextureName(imageProp.imageType)+
                    " loaded from clipboard.";
        QPixmap pixmap = qvariant_cast<QPixmap>(mimeData->imageData());
        QImage _image = pixmap.toImage();

        imageProp.glWidget_ptr->makeCurrent();
        if(glIsTexture(imageProp.normalMixerInputTexId)) imageProp.glWidget_ptr->deleteTexture(imageProp.normalMixerInputTexId);
        imageProp.normalMixerInputTexId = imageProp.glWidget_ptr->bindTexture(_image,GL_TEXTURE_2D);
        emit imageChanged();

    }
}

void FormImageProp::toggleGrungeImageSettingsGroup(bool toggle){
    imageProp.properties->GrungeOnImage.switchState(QtnPropertyStateInvisible,!toggle);
}

void FormImageProp::loadPredefinedGrunge(QString image){
    loadFile(QString(RESOURCE_BASE) + "Core/2D/grunge/" + image);
}


void FormImageProp::reloadSettings(){
    bLoading = true;

    if(imageProp.imageType == HEIGHT_TEXTURE){

        ui->horizontalSliderNormalToHeightNoiseLevel    ->setValue(imageProp.properties->NormalHeightConv.NoiseLevel);
        // The spin boxes hold the real counts and move their sliders.
        // (Small and VerySmall used to be swapped here.)
        spinBoxItersHuge     ->setValue(imageProp.properties->NormalHeightConv.Huge);
        spinBoxItersVeryLarge->setValue(imageProp.properties->NormalHeightConv.VeryLarge);
        spinBoxItersLarge    ->setValue(imageProp.properties->NormalHeightConv.Large);
        spinBoxItersMedium   ->setValue(imageProp.properties->NormalHeightConv.Medium);
        spinBoxItersSmall    ->setValue(imageProp.properties->NormalHeightConv.Small);
        spinBoxItersVerySmall->setValue(imageProp.properties->NormalHeightConv.VerySmall);
        spinBoxMaxSlope      ->setValue(imageProp.properties->NormalHeightConv.MaxSlope);
        checkBoxLegacySlopes ->setChecked(imageProp.properties->NormalHeightConv.LegacySlopes);
    }
    // input image case study
    switch(imageProp.imageType){
        case(NORMAL_TEXTURE):
        // select propper input image for normals
        ui->pushButtonConverToNormal->setEnabled(false);

        switch(imageProp.inputImageType){
            case(INPUT_FROM_NORMAL_INPUT):
                ui->comboBoxNormalInputImage->setCurrentIndex(0);
                ui->pushButtonConverToNormal->setEnabled(true);
                break;
            case(INPUT_FROM_HEIGHT_INPUT): ui->comboBoxNormalInputImage->setCurrentIndex(1); ; break;
            case(INPUT_FROM_HEIGHT_OUTPUT): ui->comboBoxNormalInputImage->setCurrentIndex(2); ; break;
            default: break;
        }
        break;
         // end of case NORMAL
        case(SPECULAR_TEXTURE):
        // select propper input image for specular

        switch(imageProp.inputImageType){
            case(INPUT_FROM_SPECULAR_INPUT): ui->comboBoxSpecularInputImage->setCurrentIndex(0); break;
            case(INPUT_FROM_DIFFUSE_INPUT) : ui->comboBoxSpecularInputImage->setCurrentIndex(0); break;
            case(INPUT_FROM_DIFFUSE_OUTPUT): ui->comboBoxSpecularInputImage->setCurrentIndex(1); break;
            case(INPUT_FROM_HEIGHT_INPUT)  : ui->comboBoxSpecularInputImage->setCurrentIndex(2); break;
            case(INPUT_FROM_HEIGHT_OUTPUT) : ui->comboBoxSpecularInputImage->setCurrentIndex(3); break;
            default: break;
        }
        break;
         // end of case SPECULAR
        case(OCCLUSION_TEXTURE):
        // select propper input image for occlusion
        ui->pushButtonConvertOcclusionFromHN->setEnabled(false);
        switch(imageProp.inputImageType){
            case(INPUT_FROM_OCCLUSION_INPUT):
                ui->comboBoxOcclusionInputImage->setCurrentIndex(0);
                ui->pushButtonConvertOcclusionFromHN->setEnabled(true);
                break;
            case(INPUT_FROM_HI_NI): ui->comboBoxOcclusionInputImage->setCurrentIndex(1); break;
            case(INPUT_FROM_HO_NO): ui->comboBoxOcclusionInputImage->setCurrentIndex(2); break;
            default: break;
        }
        break;
         // end of case OCCLUSION
        case(ROUGHNESS_TEXTURE):
        // select propper input image for roughness

        switch(imageProp.inputImageType){
            case(INPUT_FROM_ROUGHNESS_INPUT): ui->comboBoxRoughnessInputImage->setCurrentIndex(0);  break;
            case(INPUT_FROM_DIFFUSE_INPUT)  : ui->comboBoxRoughnessInputImage->setCurrentIndex(1);  break;
            case(INPUT_FROM_DIFFUSE_OUTPUT) : ui->comboBoxRoughnessInputImage->setCurrentIndex(2);  break;
            default: break;

        }
        break;
         // end of case ROUGHNESS
        case(METALLIC_TEXTURE):
        // select propper input image for roughness

        switch(imageProp.inputImageType){
            case(INPUT_FROM_METALLIC_INPUT): ui->comboBoxRoughnessInputImage->setCurrentIndex(0);  break;
            case(INPUT_FROM_DIFFUSE_INPUT) : ui->comboBoxRoughnessInputImage->setCurrentIndex(1);  break;
            case(INPUT_FROM_DIFFUSE_OUTPUT): ui->comboBoxRoughnessInputImage->setCurrentIndex(2);  break;
            default: break;
        }
        break;
         // end of case Metallic
        case(HEIGHT_TEXTURE):
        // select propper input image for roughness
        break;
         // end of case Metallic
        default:break; // do nothing
    };
    bLoading = false;
}

void FormImageProp::reloadImageSettings(){
    emit reloadSettingsFromConfigFile(imageProp.imageType);
}


void FormImageProp::pasteFromClipboard(){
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
}
void FormImageProp::copyToClipboard(){

    qDebug() << "<FormImageProp> Image :"+
                PostfixNames::getTextureName(imageProp.imageType)+
                " copied to clipboard.";

    QApplication::processEvents();
    image = imageProp.getImage();
    QApplication::clipboard()->setImage(image,QClipboard::Clipboard);
}

