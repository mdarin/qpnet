#ifndef COLORANDCHECKWIDGET_H
#define COLORANDCHECKWIDGET_H

#include <QWidget>
#include "ui_ColorAndCheckWidget.h"

class ColorAndCheckWidget : public QWidget
{
	Q_OBJECT

public:
	ColorAndCheckWidget(QWidget *parent = 0);
	~ColorAndCheckWidget();

	void setText(const QString& text);

	void setColor(const QColor& color);
	QColor color() const;

	void setData(const void* data) {m_data = data;};
	const void* data() const {return m_data;};

	bool isChecked() const;

signals:
	void toggled(bool);
	void colorChanged(const QColor&);

public slots:
	void setChecked(bool check);

private slots:
	void onColorClicked();

private:
	Ui::ColorAndCheckWidget ui;
	const void* m_data;
	QColor m_color;
};

#endif // COLORANDCHECKWIDGET_H
