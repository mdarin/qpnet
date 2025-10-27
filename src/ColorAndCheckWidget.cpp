#include "ColorAndCheckWidget.h"

#include <QColorDialog>

ColorAndCheckWidget::ColorAndCheckWidget(QWidget *parent)
	: QWidget(parent)
{
	ui.setupUi(this);

	connect(ui.checkBox, SIGNAL(toggled(bool)), SIGNAL(toggled(bool)));
	connect(ui.colorButton, SIGNAL(clicked()), SLOT(onColorClicked()));
}

ColorAndCheckWidget::~ColorAndCheckWidget()
{

}

void ColorAndCheckWidget::setColor(const QColor& color)
{
	m_color = color;
	QPixmap p(ui.colorButton->size());
	p.fill(m_color);
	ui.colorButton->setIcon(QIcon(p));
}

QColor ColorAndCheckWidget::color() const
{
	return m_color;
}

bool ColorAndCheckWidget::isChecked() const
{
	return ui.checkBox->isChecked();
}

void ColorAndCheckWidget::setChecked(bool check)
{
	ui.checkBox->setChecked(check);
}

void ColorAndCheckWidget::setText(const QString& text)
{
	ui.checkBox->setText(text);

}

void ColorAndCheckWidget::onColorClicked()
{
	QColorDialog dlg(m_color, this);
	if(QDialog::Accepted == dlg.exec())
	{
		setColor(dlg.selectedColor());
		emit colorChanged(m_color);
	}
}
