#include "propertydelegateabfloatslider.h"

#include <QtnProperty/PropertyWidget/Delegates/PropertyDelegateFactory.h>
#include <QtnProperty/PropertyWidget/Delegates/Utils/PropertyDelegateSliderBox.h>
#include <QtnProperty/PropertyWidget/Delegates/Utils/PropertyEditorHandler.h>
#include <QtnProperty/PropertyWidget/Utils/InplaceEditing.h>
#include <QtnProperty/PropertyWidget/PropertyView.h>
#include <QtnProperty/Core/Core/PropertyFloat.h>
#include <QtnProperty/Core/Core/PropertyInt.h>

#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QStyleOptionSpinBox>
#include <QKeyEvent>
#include <QWheelEvent>
#include <cmath>
#include <algorithm>

// ---------------------------------------------------------------------------
// Number properties are shown as a slider bar with a spin box next to it:
// drag the bar for quick changes, click the number (or press F2 / Enter) to
// type an exact value, or use the mouse wheel over either part for one step.
// ---------------------------------------------------------------------------

// Decimals shown for a float property: enough to show its step and one more.
static int abDecimalsFor(double step){
    if(step <= 0) return 3;
    int d = int(std::ceil(-std::log10(step))) + 1;
    return std::max(2, std::min(6, d));
}

// Per-type details: editor widget, setup and text.
template <typename PropertyClass> struct ABSpinTraits;

template <> struct ABSpinTraits<QtnPropertyFloatBase> {
    typedef QDoubleSpinBox Editor;
    static void setup(QDoubleSpinBox& e, QtnPropertyFloatBase& p){
        e.setDecimals(abDecimalsFor(p.stepValue()));
        e.setRange(p.minValue(), p.maxValue());
        e.setSingleStep(p.stepValue());
        e.setValue(p.value());
    }
    static QString text(const QtnPropertyFloatBase& p){
        return QString::number(p.value(), 'f', abDecimalsFor(p.stepValue()));
    }
    static void connectEditor(QObject* ctx, QDoubleSpinBox& e, QtnPropertyFloatBase& p){
        QObject::connect(&e, static_cast<void (QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
                         ctx, [&p](double v){ if(float(v) != p.value()) p = float(v); });
    }
};

template <> struct ABSpinTraits<QtnPropertyIntBase> {
    typedef QSpinBox Editor;
    static void setup(QSpinBox& e, QtnPropertyIntBase& p){
        e.setRange(p.minValue(), p.maxValue());
        e.setSingleStep(std::max(1, int(p.stepValue())));
        e.setValue(p.value());
    }
    static QString text(const QtnPropertyIntBase& p){
        return QString::number(p.value());
    }
    static void connectEditor(QObject* ctx, QSpinBox& e, QtnPropertyIntBase& p){
        QObject::connect(&e, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
                         ctx, [&p](int v){ if(v != p.value()) p = v; });
    }
};

// Keeps an in-place spin box and its property in sync.
template <typename PropertyClass>
class ABSpinBoxHandler: public QtnPropertyEditorHandler<PropertyClass, typename ABSpinTraits<PropertyClass>::Editor>
{
    typedef typename ABSpinTraits<PropertyClass>::Editor Editor;
public:
    ABSpinBoxHandler(PropertyClass& property, Editor& editor)
        : QtnPropertyEditorHandler<PropertyClass, Editor>(property, editor)
    {
        if (!property.isEditableByUser()) editor.setReadOnly(true);
        // Only commit on Enter, focus loss or the arrows, not on every keystroke,
        // so the image isn't reprocessed per digit.
        editor.setKeyboardTracking(false);
        ABSpinTraits<PropertyClass>::setup(editor, property);
        ABSpinTraits<PropertyClass>::connectEditor(this, editor, property);
    }
private:
    void updateEditor() override
    {
        this->editor().blockSignals(true);
        this->editor().setValue(this->property().value());
        this->editor().blockSignals(false);
    }
};

template <typename PropertyClass>
class QtnPropertyDelegateABSliderSpin: public QtnPropertyDelegateSlideBoxTyped<PropertyClass>
{
    Q_DISABLE_COPY(QtnPropertyDelegateABSliderSpin)
    typedef typename ABSpinTraits<PropertyClass>::Editor Editor;

public:
    QtnPropertyDelegateABSliderSpin(PropertyClass& owner)
        : QtnPropertyDelegateSlideBoxTyped<PropertyClass>(owner)
    {}

protected:
    // width of the number box on the right of the value column
    static int spinWidth(const QRect& valueRect){
        return std::min(78, valueRect.width() / 2);
    }

    // Split the value column: bar on the left, number box on the right.
    bool createSubItemValueImpl(QtnDrawContext& context, QtnSubItem& subItemValue) override
    {
        m_spinRect = subItemValue.rect;
        int w = spinWidth(subItemValue.rect);
        m_spinRect.setLeft(subItemValue.rect.right() - w + 1);
        subItemValue.rect.setRight(m_spinRect.left() - 3);
        return QtnPropertyDelegateSlideBox::createSubItemValueImpl(context, subItemValue);
    }

    void createSubItemsImpl(QtnDrawContext& context, QList<QtnSubItem>& subItems) override
    {
        m_spinRect = QRect();
        QtnPropertyDelegateSlideBox::createSubItemsImpl(context, subItems);
        if(!m_spinRect.isValid()) return;

        QtnSubItem spinItem;
        spinItem.rect = m_spinRect;
        spinItem.setTextAsTooltip("Click to type a value; mouse wheel for one step");

        spinItem.drawHandler = [this](QtnDrawContext& c, const QtnSubItem& item){
            QStyleOptionSpinBox opt;
            c.initStyleOption(opt);
            opt.rect = item.rect.adjusted(0, 1, 0, -1);
            opt.frame = true;
            opt.buttonSymbols = QAbstractSpinBox::UpDownArrows;
            opt.stepEnabled = QAbstractSpinBox::StepUpEnabled | QAbstractSpinBox::StepDownEnabled;
            opt.subControls = QStyle::SC_SpinBoxFrame | QStyle::SC_SpinBoxUp |
                              QStyle::SC_SpinBoxDown | QStyle::SC_SpinBoxEditField;
            c.style()->drawComplexControl(QStyle::CC_SpinBox, &opt, c.painter, c.widget);
            QRect textRect = c.style()->subControlRect(QStyle::CC_SpinBox, &opt,
                                                       QStyle::SC_SpinBoxEditField, c.widget);
            // some styles return it relative to the spin box itself
            if(!opt.rect.contains(textRect.center())) textRect.translate(opt.rect.topLeft());
            c.painter->save();
            c.painter->setPen(c.palette().color(QPalette::Text));
            c.painter->drawText(textRect.adjusted(2, 0, -2, 0), Qt::AlignVCenter | Qt::AlignRight,
                                ABSpinTraits<PropertyClass>::text(this->owner()));
            c.painter->restore();
        };

        spinItem.eventHandler = [this](QtnEventContext& c, const QtnSubItem& item) -> bool {
            bool doEdit = false;
            switch (c.eventType()){
            case QEvent::MouseButtonDblClick:
            case QEvent::MouseButtonRelease:
                doEdit = true;
                break;
            case QEvent::KeyPress: {
                int key = c.eventAs<QKeyEvent>()->key();
                doEdit = (key == Qt::Key_F2) || (key == Qt::Key_Return) || (key == Qt::Key_Enter);
            } break;
            case QEvent::Wheel: {
                int steps = c.eventAs<QWheelEvent>()->angleDelta().y() / 120;
                if(steps) this->incrementPropertyValue(steps);
                return true;
            }
            default:
                break;
            }
            if(!doEdit) return false;

            Editor* editor = new Editor(c.widget->viewport());
            editor->setGeometry(item.rect);
            editor->setObjectName("QtnPropertyValueEditor");
            new ABSpinBoxHandler<PropertyClass>(this->owner(), *editor);
            editor->selectAll();
            editor->show();
            qtnStartInplaceEdit(editor);
            return true;
        };

        subItems.append(spinItem);
    }

    // The bar without its number (the number box shows it); while dragging,
    // the value being dragged to is shown on the bar.
    void draw(QtnDrawContext& context, const QtnSubItem& item) override
    {
        bool dragging = item.state() == QtnSubItemStatePushed;
        float valuePart = dragging ? this->dragValuePart() : this->propertyValuePart();
        if (valuePart < 0) return;

        QColor border = (item.state() == QtnSubItemStateNone) ? this->m_boxFillColor
                                                              : this->m_boxFillColor.darker(150);
        QRect boxRect = item.rect.adjusted(2, 2, -2, -2);
        QRect valueRect = boxRect;
        valueRect.setWidth(int(valuePart * boxRect.width()));

        auto& painter = *context.painter;
        painter.save();
        painter.fillRect(valueRect, this->m_boxFillColor);
        painter.setPen(border);
        painter.drawRect(valueRect);
        if (this->m_drawBorder) painter.drawRect(boxRect);
        painter.restore();

        if(dragging){
            boxRect.adjust(context.widget->valueLeftMargin(), 0, 0, 0);
            qtnDrawValueText(this->valuePartToStr(valuePart), painter, boxRect,
                             this->state(context.isActive, item.state()), nullptr);
        }
    }

private:
    QRect m_spinRect;
};

void regABSliderDelegates()
{
    QtnPropertyDelegateFactory::staticInstance()
        .registerDelegateDefault(&QtnPropertyFloatBase::staticMetaObject
                                , &qtnCreateDelegate<QtnPropertyDelegateABSliderSpin<QtnPropertyFloatBase>, QtnPropertyFloatBase>
                                , "SliderBox");

    QtnPropertyDelegateFactory::staticInstance()
        .registerDelegateDefault(&QtnPropertyIntBase::staticMetaObject
                                , &qtnCreateDelegate<QtnPropertyDelegateABSliderSpin<QtnPropertyIntBase>, QtnPropertyIntBase>
                                , "SliderBox");
}
