#include "StatisticsSettings.h"

#include <QApplication>
#include <QSettings>
#include <QStringList>

#define PLACE_GROUP_NAME "PlaceStatisticsQuickSettings"
#define TRANSITION_GROUP_NAME "TransitionStatisticsQuickSettings"

StatisticsSettings loadSettings(const QString& groupName)
{
	QSettings s(qApp->organizationName(), qApp->applicationName());
	if(!s.childGroups().contains(groupName)) return StatisticsSettings();
	else
	{
		StatisticsSettings result;
		s.beginGroup(groupName);

		StatisticsSettings def;
		result.collectProbabilityDensity = s.value("collectProbabilityDensity", def.collectProbabilityDensity).toBool();
		result.densityMinMaxDetermination =  static_cast<StatisticsSettings::DensityMinMaxDetermination>(s.value("densityMinMaxDetermination", def.densityMinMaxDetermination).toInt());
		result.densityAutoMinMaxSteps = s.value("densityAutoMinMaxSteps", def.densityAutoMinMaxSteps).toInt();
		result.densityManualMin = s.value("densityManualMin", def.densityManualMin).toInt();
		result.densityManualMax = s.value("densityManualMax", def.densityManualMax).toInt();
		result.densityBinsCount = s.value("densityBinsCount", def.densityBinsCount).toInt();
		result.collectCumulativeDistribution = s.value("collectCumulativeDistribution", def.collectCumulativeDistribution).toBool();
		result.cumulativeDistributionCellsCount = s.value("cumulativeDistributionCellsCount", def.cumulativeDistributionCellsCount).toInt();
		result.collectHistory = s.value("collectHistory", def.collectHistory).toBool();
		result.historyFileName = s.value("historyFileName", def.historyFileName).toString();

		s.endGroup();
		return result;
	}
}

void saveSettings(const StatisticsSettings &settings, const QString& groupName)
{
	QSettings s(qApp->organizationName(), qApp->applicationName());
	s.beginGroup(groupName);

	s.setValue("collectProbabilityDensity", settings.collectProbabilityDensity);
	s.setValue("densityMinMaxDetermination", settings.densityMinMaxDetermination);
	s.setValue("densityAutoMinMaxSteps", settings.densityAutoMinMaxSteps);
	s.setValue("densityManualMin", settings.densityManualMin);
	s.setValue("densityManualMax", settings.densityManualMax);
	s.setValue("densityBinsCount", settings.densityBinsCount);
	s.setValue("collectCumulativeDistribution", settings.collectCumulativeDistribution);
	s.setValue("cumulativeDistributionCellsCount", settings.cumulativeDistributionCellsCount);
	s.setValue("collectHistory", settings.collectHistory);
	s.setValue("historyFileName", settings.historyFileName);

	s.endGroup();
}

StatisticsSettings StatisticsSettings::Invalid()
{
	StatisticsSettings s;
	s.m_isValid = false;
	return s;
}


StatisticsSettings StatisticsSettings::quickPlaceSettings()
{
	return loadSettings(PLACE_GROUP_NAME);
}

void StatisticsSettings::saveQuickPlaceSettings(const StatisticsSettings& settings)
{
	saveSettings(settings, PLACE_GROUP_NAME);
}

StatisticsSettings StatisticsSettings::quickTransitionSettings()
{
	return loadSettings(TRANSITION_GROUP_NAME);
}

void StatisticsSettings::saveQuickTransitionSettings(const StatisticsSettings& settings)
{
	saveSettings(settings, TRANSITION_GROUP_NAME);
}

//////////////////////////////////////////////////////////////////////////
// StatisticsSettings
//////////////////////////////////////////////////////////////////////////
StatisticsSettings::StatisticsSettings()
: collectProbabilityDensity(true)
, densityMinMaxDetermination(MinMaxAuto)
, densityAutoMinMaxSteps(10000)
, densityManualMin(0)
, densityManualMax(100)
, densityBinsCount(20)
, collectCumulativeDistribution(true)
, cumulativeDistributionCellsCount(20)
, collectHistory(false)
, m_isValid(true)
{
}

bool StatisticsSettings::operator==(const StatisticsSettings& s) const
{
	return	s.collectCumulativeDistribution == collectCumulativeDistribution &&
			s.collectHistory == collectHistory &&
			s.collectProbabilityDensity == collectProbabilityDensity &&
			s.cumulativeDistributionCellsCount == cumulativeDistributionCellsCount &&
			s.densityAutoMinMaxSteps == densityAutoMinMaxSteps &&
			s.densityBinsCount == densityBinsCount &&
			s.densityManualMax == densityManualMax &&
			s.densityManualMin == densityManualMin &&
			s.densityMinMaxDetermination == densityMinMaxDetermination &&
			s.historyFileName == historyFileName;
}

