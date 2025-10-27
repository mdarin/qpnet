#include "StatisticsDialog.h"

#include <QFileDialog>


StatisticsDialog::StatisticsDialog(const QString& objName, Type type, QWidget *parent)
	: m_type(type), QDialog(parent)
{
	ui.setupUi(this);

	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);//уберём кнопку с вопросительным знаком
	setWindowTitle(QString(tr("Statistics for %1")).arg(objName));

	connect(ui.bSelectHistoryFile, SIGNAL(clicked()), this, SLOT(onSelectHistoryFile()));

	connect(ui.bSaveAsQuickSettings, SIGNAL(clicked()), this, SLOT(onSaveAsQuickSettings()));

	connect(ui.gbCollectProbabilityDensity, SIGNAL(toggled(bool)), this, SLOT(onSomethingChanged()));
	connect(ui.rbDensityMinMaxAuto, SIGNAL(toggled(bool)), this, SLOT(onSomethingChanged()));
	connect(ui.sbDensityMinMaxAutoSteps, SIGNAL(valueChanged(int)), this, SLOT(onSomethingChanged()));
	connect(ui.rbDensityMinMaxManual, SIGNAL(toggled(bool)), this, SLOT(onSomethingChanged()));
	connect(ui.sbDensityMinMaxManualMin, SIGNAL(valueChanged(int)), this, SLOT(onSomethingChanged()));
	connect(ui.sbDensityMinMaxManualMax, SIGNAL(valueChanged(int)), this, SLOT(onSomethingChanged()));
	connect(ui.sbDensityBinsCount, SIGNAL(valueChanged(int)), this, SLOT(onSomethingChanged()));
	connect(ui.gbCollectCumulativeDistribution, SIGNAL(toggled(bool)), this, SLOT(onSomethingChanged()));
	connect(ui.sbCumDistribSegmentsCount, SIGNAL(valueChanged(int)), this, SLOT(onSomethingChanged()));
	connect(ui.gbCollectHistory, SIGNAL(toggled(bool)), this, SLOT(onSomethingChanged()));
	connect(ui.lHistoryFileName, SIGNAL(textChanged(const QString&)), SLOT(onSomethingChanged()));

	onSomethingChanged();
}

StatisticsDialog::~StatisticsDialog()
{

}

void StatisticsDialog::setSettings(const StatisticsSettings& settings)
{
	ui.gbCollectProbabilityDensity->setChecked(settings.collectProbabilityDensity);
	if(settings.densityMinMaxDetermination == StatisticsSettings::MinMaxAuto) ui.rbDensityMinMaxAuto->setChecked(true);
	else if(settings.densityMinMaxDetermination == StatisticsSettings::MinMaxManual) ui.rbDensityMinMaxManual->setChecked(true);
	ui.sbDensityMinMaxAutoSteps->setValue(settings.densityAutoMinMaxSteps);
	ui.sbDensityMinMaxManualMin->setValue(settings.densityManualMin);
	ui.sbDensityMinMaxManualMax->setValue(settings.densityManualMax);
	ui.sbDensityBinsCount->setValue(settings.densityBinsCount);
	ui.gbCollectCumulativeDistribution->setChecked(settings.collectCumulativeDistribution);
	ui.sbCumDistribSegmentsCount->setValue(settings.cumulativeDistributionCellsCount);
	ui.gbCollectHistory->setChecked(settings.collectHistory);
	ui.lHistoryFileName->setText(settings.historyFileName);

	onSomethingChanged();
}

StatisticsSettings StatisticsDialog::settings() const
{
	StatisticsSettings result;
	result.collectProbabilityDensity = ui.gbCollectProbabilityDensity->isChecked();
	if(ui.rbDensityMinMaxAuto->isChecked()) result.densityMinMaxDetermination = StatisticsSettings::MinMaxAuto;
	else if(ui.rbDensityMinMaxManual->isChecked()) result.densityMinMaxDetermination = StatisticsSettings::MinMaxManual;
	result.densityAutoMinMaxSteps = ui.sbDensityMinMaxAutoSteps->value();
	result.densityManualMin = ui.sbDensityMinMaxManualMin->value();
	result.densityManualMax = ui.sbDensityMinMaxManualMax->value();
	result.densityBinsCount = ui.sbDensityBinsCount->value();
	result.collectCumulativeDistribution = ui.gbCollectCumulativeDistribution->isChecked();
	result.cumulativeDistributionCellsCount = ui.sbCumDistribSegmentsCount->value();
	result.collectHistory = ui.gbCollectHistory->isChecked();
	result.historyFileName = ui.lHistoryFileName->text();

	return result;
}

void StatisticsDialog::onSaveAsQuickSettings() const
{
	if(m_type == TypeForPlace) StatisticsSettings::saveQuickPlaceSettings(settings());
	else if(m_type == TypeForTrans) StatisticsSettings::saveQuickTransitionSettings(settings());
	ui.bSaveAsQuickSettings->setEnabled(false);
}

void StatisticsDialog::onSomethingChanged()
{
	StatisticsSettings quickSettings;
	if(m_type == TypeForPlace) quickSettings = StatisticsSettings::quickPlaceSettings();
	else if(m_type == TypeForTrans) quickSettings = StatisticsSettings::quickTransitionSettings();
	ui.bSaveAsQuickSettings->setEnabled( settings() != quickSettings );
}

void StatisticsDialog::onSelectHistoryFile()
{
	QString path = QFileDialog::getSaveFileName(this, tr("Save history to..."), ui.lHistoryFileName->text(), tr("Comma-Separated Values (*.csv);;Text files (*.txt)"));
	if( !path.isEmpty() )
	{
		ui.lHistoryFileName->setText(path);
	}

}

