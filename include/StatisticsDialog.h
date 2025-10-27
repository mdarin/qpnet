#ifndef StatisticsDialog_h__
#define StatisticsDialog_h__

#include <QDialog>
#include "ui_StatisticsDialog.h"

#include <StatisticsSettings.h>

class StatisticsDialog : public QDialog
{
	Q_OBJECT

public:
	~StatisticsDialog();

	void setSettings(const StatisticsSettings& settings);
	StatisticsSettings settings() const;

protected:
	enum Type {TypeForPlace, TypeForTrans} m_type;
	StatisticsDialog(const QString& objName, Type type,  QWidget *parent = 0);

private slots:
	void onSaveAsQuickSettings() const;
	void onSelectHistoryFile();
	void onSomethingChanged();

private:
	Ui::StatisticsDialog ui;
};

class PlaceStatisticsDialog : public StatisticsDialog
{
public:
	PlaceStatisticsDialog(const QString& placeName, QWidget *parent = 0)
		: StatisticsDialog(placeName, StatisticsDialog::TypeForPlace, parent) {}
};

class TransitionStatisticsDialog : public StatisticsDialog
{
public:
	TransitionStatisticsDialog(const QString& transName, QWidget *parent = 0)
		: StatisticsDialog(transName, StatisticsDialog::TypeForTrans, parent) {}
};

#endif // StatisticsDialog_h__
