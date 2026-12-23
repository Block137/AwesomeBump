#ifndef FORMIMAGEPROP_H
#define FORMIMAGEPROP_H

#include <QWidget>
#include <QImage>
#include <QDir>
#include <QFileDialog>
#include <QDebug>
#include <QMessageBox>
#include <QImageReader>
#include <QStandardPaths>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QSlider>
#include <QLabel>


#include "formimagebase.h"
#include "dialogheightcalculator.h"


namespace Ui {
class FormImageProp;
}

class FormImageProp : public FormImageBase
{
    Q_OBJECT

public:
    explicit FormImageProp(QMainWindow *parent = 0, QGLWidget* qlW_ptr = 0);
    void setImage(QImage image);
    void setPtrToGLWidget(QGLWidget* ptr){ imageProp.glWidget_ptr = ptr;  }

    void setupPopertiesGUI();
    void reloadSettings();
    bool loadFile(const QString &fileName);

    ~FormImageProp();

public slots:

    void propertyChanged(const QtnPropertyBase* changedProperty,
                         const QtnPropertyBase* firedProperty,
                         QtnPropertyChangeReason reason);
    void propertyFinishedEditing();
    void applyBaseConversion(const QtnPropertyButton* button); // convert Basemap to other textures
    void pasteNormalFromClipBoard(const QtnPropertyButton*);

    void reloadImageSettings();
    void pasteFromClipboard();
    void copyToClipboard();

    void updateComboBoxes(int index);
    void updateGuiSpinBoxesAndLabes(int);
    void updateSlidersOnRelease();

    void applyHeightToNormalConversion();
    void applyNormalToHeightConversion();
    void applyBaseConversionConversion();    
    void applyHeightNormalToOcclusionConversion();

    /**
     * Restore to default settings.
     */

    void showHeightCalculatorDialog();
    void pickColorFromImage(QtnPropertyABColor *property);

    // normal mixer
    void pasteNormalFromClipBoard();

    // grunge
    void toggleGrungeImageSettingsGroup(bool toggle);    
    void loadPredefinedGrunge(QString);

signals:
    void reloadSettingsFromConfigFile(TextureTypes type);
    void imageChanged();
    void imageLoaded(int width,int height);
    void conversionHeightToNormalApplied();
    void conversionNormalToHeightApplied();
    void conversionBaseConversionApplied();
    void conversionHeightNormalToOcclusionApplied();
    void recalculateOcclusion();
    void toggleColorPickingApplied(bool toggle);
    void pickImageColor( QtnPropertyABColor* property);
    void toggleGrungeSettings(bool toggle);


private:

    void pasteImageFromClipboard(QImage& _image);

    // Normal-to-height iteration counts: a spin box next to each slider
    // holds the real value, so counts beyond the slider's range can be typed.
    QSpinBox* setupIterationSpinBox(QSlider* slider, QLabel* valueLabel);
    QSpinBox *spinBoxItersHuge, *spinBoxItersVeryLarge, *spinBoxItersLarge,
             *spinBoxItersMedium, *spinBoxItersSmall, *spinBoxItersVerySmall;
    QDoubleSpinBox* spinBoxMaxSlope; // largest slope used when converting normals to height
    QCheckBox*      checkBoxLegacySlopes; // original 5.1 slopes, for comparison


    Ui::FormImageProp *ui;
    DialogHeightCalculator      *heightCalculator;     // height calculator tool


public:
    static bool bLoading;
    bool bOpenNormalMapMixer;


};

#endif // FORMIMAGEPROP_H

