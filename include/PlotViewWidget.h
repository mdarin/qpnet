#ifndef PlotViewWidget_h__
#define PlotViewWidget_h__

#include "ui_PlotViewWidget.h"
#include <QMutex>

#include "StatisticsSettings.h"
#include "ColorSequence.h"

class Object;
class Place;
class Transition;
class StatisticsModel;
class QwtPlotMarker;
class QwtPlotGrid;

class PlotViewWidget : public QWidget
{
	Q_OBJECT

public:
	enum PlotMode	///< режимы отображения виджета
	{
		PlotPlaceDensity,
		PlotPlaceCumulativeDistribution,
		PlotPlaceEND,
		PlotTransIntervalDensity,
		PlotTransIntervalCumulativeDistribution
	};

	PlotViewWidget(QWidget *parent = 0, Qt::WindowFlags f = 0);
	~PlotViewWidget();

	void setModel(StatisticsModel* model);
	void setPlotMode(PlotMode mode);

signals:
	void listContextMenu(const Place*);
	void listContextMenu(const Transition*);

private slots:
	void onLayoutChanged();
	void onModelReset();
	void onRowsAboutToBeRemoved(const QModelIndex & parent, int start, int end);

	void onCbPlotIndexChanged(int idx);
	void onShowObjectToggled(bool);
	void onColorChanged(const QColor&);
	void onListItemClicked(QListWidgetItem *current);
	void onListContextMenu(const QPoint& pos);

private:
	Ui::PlotViewWidget ui;
	QwtPlotGrid* m_grid;
	QwtPlotMarker* m_origin;

	StatisticsModel* m_model;
	QModelIndex m_curRootIndex;	///< текущий корневой индекс модели (места или переходы)

	struct record {QwtPlotItem* plotItem; QwtPlotMarker* meanMarker; QListWidgetItem* listItem; };	///< струкрута, описывающая один из отображаемых объектов
	typedef QMap<const Object*, record> TCurrentObjectsMap;
	TCurrentObjectsMap m_currentObjects;	///< описания оботражаемых сейчас объектов

	/**	Данные об оъекте, хранимые всё время работы виджета */
	struct persistentInfo
	{
		persistentInfo();

		bool isShown;	///< отображать ли график для объекта
		QColor color;	///< каким цветом рисовать график
	};
	typedef QMap<const Object*, persistentInfo> TPersistentInfoMap;
	TPersistentInfoMap m_persistentInfo;	///< информация об объектах, хранимая всё время работы виджета

	ColorSequence m_colorSequence;

	QMutex m_replotMutex;

	void clearAll();	///< очистить список текущих объектов, удалить графики
	void updateWidget();///< обновить список текущих объектов, графики

	void removeObject(TCurrentObjectsMap::iterator i);
	bool hasRequiredData(const StatisticsSettings& settings);	///< включен ли в настройках сбор данных, необходимых в текушем режиме
	void addPlot(const QModelIndex& idx, const QColor& color, record& record);	///< добавить график для объекта
	void updatePlotData(record& r, const QModelIndex& idx);	///< обновить данные графика
	void setSelected(record& r, bool selected);	///< выделить графиги, соответствующие записи

	inline PlotMode currentPlotMode() const;	///< текущий режим отображения
};

#endif // PlotViewWidget_h__