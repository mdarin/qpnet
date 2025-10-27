#include "PlotViewWidget.h"

#include <QPen>

#include <Qwt/src/qwt_plot_curve.h>
#include <qwt/src/qwt_plot_histogram.h>
#include <Qwt/src/qwt_plot_magnifier.h>
#include <Qwt/src/qwt_plot_panner.h>
#include <Qwt/src/qwt_plot_grid.h>
#include <Qwt/src/qwt_plot_marker.h>

#include "StatisticsModel.h"
#include "place.h"
#include "transitions.h"
#include "CustomSeriesData.h"
#include "ColorAndCheckWidget.h"

PlotViewWidget::PlotViewWidget(QWidget *parent, Qt::WindowFlags f)
: QWidget(parent, f)
, m_model(NULL)
{
	ui.setupUi(this);
	setWindowTitle(tr("Plot view"));
	ui.cbPlots->addItem(tr("Place - probability density"), PlotPlaceDensity);
	ui.cbPlots->addItem(tr("Place - cumulative distribution"), PlotPlaceCumulativeDistribution);
	ui.cbPlots->addItem(tr("Transition - interval probability density"), PlotTransIntervalDensity);
	ui.cbPlots->addItem(tr("Transition - interval cumulative distribution"), PlotTransIntervalCumulativeDistribution);
	ui.cbPlots->setCurrentIndex(0);
	connect(ui.cbPlots, SIGNAL(currentIndexChanged(int)), SLOT(onCbPlotIndexChanged(int)));
	connect(ui.listObjects, SIGNAL(itemClicked(QListWidgetItem*)), SLOT(onListItemClicked(QListWidgetItem*)));
	ui.listObjects->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui.listObjects, SIGNAL(customContextMenuRequested(const QPoint&)), this, SLOT(onListContextMenu(const QPoint&)));

	//����� �����
	m_grid = new QwtPlotGrid();
	m_grid->enableY(true);
	m_grid->enableX(true);
	m_grid->setPen(Qt::darkGray, 1.0f, Qt::DotLine);
	m_grid->setZ(0.0f);
	m_grid->attach(ui.plot);
	
	ui.plot->setAxisMaxMajor(QwtPlot::yLeft, 11);
	ui.plot->setAxisMaxMajor(QwtPlot::xBottom, 11);

	// ������ ���������
	m_origin = new QwtPlotMarker();
	m_origin->setLineStyle(QwtPlotMarker::Cross);
	m_origin->setLinePen(QPen(Qt::black, 0, Qt::DashLine));
	m_origin->setValue(0.0f, 0.0f);
	m_origin->setZ(0.0f);
	m_origin->attach(ui.plot);

	//����������� � ���
	QwtPlotPanner* panner = new QwtPlotPanner( ui.plot->canvas() );
	panner->setAxisEnabled(QwtPlot::yLeft, false);
	QwtPlotMagnifier* magnifier = new QwtPlotMagnifier(ui.plot->canvas());
	magnifier->setAxisEnabled(QwtPlot::yLeft, false);
}

PlotViewWidget::~PlotViewWidget()
{

}

void PlotViewWidget::setModel(StatisticsModel* model)
{
	if(model == m_model) return;
	if(m_model != NULL)
	{//���������� �� ������ ������
		m_model->disconnect(this);
	}
	m_model = model;
	connect(m_model, SIGNAL(layoutChanged()), SLOT(onLayoutChanged()));
	connect(m_model, SIGNAL(modelReset()), SLOT(onModelReset()));
	connect(m_model, SIGNAL(rowsAboutToBeRemoved(const QModelIndex &, int, int)), SLOT(onRowsAboutToBeRemoved(const QModelIndex &, int, int)));

	onCbPlotIndexChanged(ui.cbPlots->currentIndex());
}

void PlotViewWidget::onLayoutChanged()
{
	updateWidget();
}

void PlotViewWidget::onModelReset()
{
	clearAll();
	updateWidget();
}

void PlotViewWidget::onRowsAboutToBeRemoved(const QModelIndex& parent, int start, int end)
{
	if(parent != m_curRootIndex) return;
	m_replotMutex.lock();

	for(int row = start; row <= end; ++row)
	{
		QModelIndex idx(m_model->index(row, 0, parent));
		const Object* p = idx.data(StatisticsModel::ObjectBasePtrRole).value<const Object*>();
		//if(currentPlotMode() < PlotPlaceEND) p = idx.data(PlaceTransitionStatisticsModel::ObjectPtrRole).value<const Place*>();
		//else p = idx.data(PlaceTransitionStatisticsModel::ObjectPtrRole).value<const Transition*>();
		TCurrentObjectsMap::iterator i = m_currentObjects.find(p);
		if(i != m_currentObjects.end()) removeObject(i);
	}

	m_replotMutex.unlock();
}

void PlotViewWidget::onCbPlotIndexChanged(int idx)
{
	switch(ui.cbPlots->itemData(idx).toInt())
	{
	case PlotPlaceDensity:
	case PlotPlaceCumulativeDistribution:
		m_curRootIndex = m_model->PlacesRootIndex();
		break;
	case PlotTransIntervalDensity:
	case PlotTransIntervalCumulativeDistribution:
		m_curRootIndex = m_model->TransitionsRootIndex();
		break;
	default:
		m_curRootIndex = QModelIndex();
		break;
	}
	ui.gbObjects->setTitle(m_curRootIndex.data().toString());
	clearAll();
	updateWidget();
}

void PlotViewWidget::updateWidget()
{
	if(!m_curRootIndex.isValid()) return;

	for(int row = 0; row < m_model->rowCount(m_curRootIndex); ++row)
	{
		QModelIndex idx(m_model->index(row, 0, m_curRootIndex));
		const Object* object = idx.data(StatisticsModel::ObjectBasePtrRole).value<const Object*>();
		StatisticsSettings settings = idx.data(StatisticsModel::SettingsRole).value<StatisticsSettings>();
		TCurrentObjectsMap::iterator i = m_currentObjects.find(object);
		if(hasRequiredData(settings))
		{//���� ������ ����� ���� ������� � ������� ������
			if(i == m_currentObjects.end())
			{//���� ���� ������ ��� �� �������
				//������� ������� � ������
				QListWidgetItem* item = new QListWidgetItem;
				QVariant ptrData;
				ptrData.setValue<const Object*>(object);
				item->setData(Qt::UserRole, ptrData);
				ui.listObjects->addItem(item);
				ColorAndCheckWidget* ccw = new ColorAndCheckWidget;
				ccw->setText(object->getName());
				ccw->setData(object);

				persistentInfo& perInfo = m_persistentInfo[object];
				if(perInfo.color == Qt::color0) perInfo.color = m_colorSequence.getNextColor();
				ccw->setChecked(perInfo.isShown);
				ccw->setColor(perInfo.color);
				item->setSizeHint(ccw->minimumSizeHint());
				ui.listObjects->setItemWidget(item, ccw);
				connect(ccw, SIGNAL(toggled(bool)), SLOT(onShowObjectToggled(bool)));
				connect(ccw, SIGNAL(colorChanged(const QColor&)), SLOT(onColorChanged(const QColor&)));
				//������� ������ � ������� ������� ��������
				record r;
				addPlot(idx, ccw->color(), r);
				r.listItem = item;
				r.plotItem->setVisible(perInfo.isShown);
				r.meanMarker->setVisible(perInfo.isShown);
				m_currentObjects[object] = r;
			}
			else
			{//���� ���� ������ ��� ������� - ������� ������
				updatePlotData(*i, idx);
				bool isShown = m_persistentInfo[object].isShown;
				i->plotItem->setVisible(isShown);
				i->meanMarker->setVisible(isShown);
			}
		}
		else
		{//���� ������ �� ����� ���� ������� � ������� ������
			if(i != m_currentObjects.end())
			{//���� ���� ������ ������������ - ����� ���
				removeObject(i);
			}
		}
	}
	m_replotMutex.lock();
	ui.plot->replot();
	m_replotMutex.unlock();
}

bool PlotViewWidget::hasRequiredData(const StatisticsSettings& settings)
{
	switch(currentPlotMode())
	{
	case PlotPlaceDensity:
	case PlotTransIntervalDensity:
		return settings.collectProbabilityDensity;
	case PlotPlaceCumulativeDistribution:
	case PlotTransIntervalCumulativeDistribution:
		return settings.collectCumulativeDistribution;
	default: return false;
	}
}

void PlotViewWidget::addPlot(const QModelIndex& idx, const QColor& color, record& record)
{
	switch(currentPlotMode())
	{
	case PlotPlaceDensity:
	case PlotTransIntervalDensity:
		{
			HistogramData* data = new HistogramData;
			data->setData(idx.data(StatisticsModel::ProbabilityDensityRole).value<THistogram>());
			QwtPlotHistogram* hist = new QwtPlotHistogram;
			QPen p(hist->pen());
			p.setColor(color);
			hist->setPen(p);
			hist->setData(data);
			hist->attach(ui.plot);
			record.plotItem = hist;
		}
		break;
	case PlotPlaceCumulativeDistribution:
	case PlotTransIntervalCumulativeDistribution:
		{
			CurveData* data = new CurveData;
			data->setData(idx.data(StatisticsModel::CumulativeDistributionRole).value<THistogram>());
			QwtPlotCurve* curve = new QwtPlotCurve;
			QPen p(curve->pen());
			p.setColor(color);
			curve->setPen(p);
			curve->setData(data);
			curve->attach(ui.plot);
			record.plotItem = curve;
		}
	}

	QwtPlotMarker* meanMarker = new QwtPlotMarker;
	meanMarker->setLineStyle(QwtPlotMarker::VLine);
	QPen pen = meanMarker->linePen();
	pen.setWidth(2);
	pen.setColor(color);
	meanMarker->setLinePen(pen);
	meanMarker->attach(ui.plot);
	record.meanMarker = meanMarker;

	
}

void PlotViewWidget::updatePlotData(record& r, const QModelIndex& idx)
{
	switch(currentPlotMode())
	{
	case PlotPlaceDensity:
	case PlotTransIntervalDensity:
		{
			HistogramData* data = new HistogramData;
			data->setData(idx.data(StatisticsModel::ProbabilityDensityRole).value<THistogram>());
			QwtPlotHistogram* hist = static_cast<QwtPlotHistogram*>(r.plotItem);
			hist->setData(data);
		}
		break;
	case PlotPlaceCumulativeDistribution:
	case PlotTransIntervalCumulativeDistribution:
		{
			CurveData* data = new CurveData;
			data->setData(idx.data(StatisticsModel::CumulativeDistributionRole).value<THistogram>());
			QwtPlotCurve* curve = static_cast<QwtPlotCurve*>(r.plotItem);
			curve->setData(data);
		}
	}
	r.meanMarker->setXValue(idx.data(StatisticsModel::MeanRole).toDouble());
}

void PlotViewWidget::clearAll()
{
	m_origin->detach();

	ui.listObjects->clear();
	ui.plot->detachItems(QwtPlotItem::Rtti_PlotCurve);
	ui.plot->detachItems(QwtPlotItem::Rtti_PlotHistogram);
	ui.plot->detachItems(QwtPlotItem::Rtti_PlotMarker);
	m_currentObjects.clear();

	m_origin->attach(ui.plot);
}

void PlotViewWidget::onShowObjectToggled(bool show)
{
	ColorAndCheckWidget* ccw = static_cast<ColorAndCheckWidget*>(sender());
	const Object* p = static_cast<const Object*>(ccw->data());
	m_persistentInfo[p].isShown = show;
}

void PlotViewWidget::onColorChanged(const QColor& color)
{
	ColorAndCheckWidget* ccw = static_cast<ColorAndCheckWidget*>(sender());
	const Object* p = static_cast<const Object*>(ccw->data());
	m_persistentInfo[p].color = color;

	clearAll();
	updateWidget();
}

PlotViewWidget::PlotMode PlotViewWidget::currentPlotMode() const
{
	return static_cast<PlotMode>(ui.cbPlots->itemData(ui.cbPlots->currentIndex()).toInt());
}

void PlotViewWidget::onListItemClicked(QListWidgetItem *current)
{
	if(current == NULL) return;
	const Object* p = current->data(Qt::UserRole).value<const Object*>();
	for(TCurrentObjectsMap::iterator i = m_currentObjects.begin(); i != m_currentObjects.end(); ++i)
	{
		setSelected(*i, i.key() == p);
	}
}

void PlotViewWidget::setSelected(record& r, bool selected)
{
	switch(currentPlotMode())
	{
	case PlotPlaceCumulativeDistribution:
	case PlotTransIntervalCumulativeDistribution:
		{
			QwtPlotCurve* curve = static_cast<QwtPlotCurve*>(r.plotItem);
			QPen pen = curve->pen();
			pen.setWidth(selected ? 2.0 : 1.0);
			curve->setZ(selected ? 1.0 : 0.0);
			curve->setPen(pen);
		}
		break;
	case PlotPlaceDensity:
	case PlotTransIntervalDensity:
		{
			QwtPlotHistogram* hist = static_cast<QwtPlotHistogram*>(r.plotItem);
			QPen pen = hist->pen();
			pen.setWidth(selected ? 2.0 : 1.0);
			hist->setZ(selected ? 1.0 : 0.0);
			hist->setPen(pen);
		}
		break;
	}
	r.meanMarker->setZ(selected ? 1.0 : 0.0);
}

void PlotViewWidget::removeObject(TCurrentObjectsMap::iterator i)
{
	i->plotItem->detach();
	i->meanMarker->detach();
	delete i->plotItem;
	delete i->meanMarker;
	QListWidgetItem* listItem = i->listItem;
	m_currentObjects.erase(i);
	delete listItem;	// ������� ����� �������� �� m_currentObjects, ��� ��� ��� ������� ����� ���������� ������� � ������
	
}

void PlotViewWidget::onListContextMenu(const QPoint& pos)
{
	QListWidgetItem* item = ui.listObjects->itemAt(pos);
	if(!item) return;
	const Object* p = item->data(Qt::UserRole).value<const Object*>();
	if(currentPlotMode() < PlotPlaceEND)
	{
		emit listContextMenu(static_cast<const Place*>(p));
	}
	else
	{
		emit listContextMenu(static_cast<const Transition*>(p));
	}
}

void PlotViewWidget::setPlotMode(PlotMode mode)
{
	if(mode == PlotPlaceEND) mode = PlotPlaceDensity;
	ui.cbPlots->setCurrentIndex(ui.cbPlots->findData(mode));
}

//////////////////////////////////////////////////////////////////////////
// PlotViewWidget::persistentInfo
//////////////////////////////////////////////////////////////////////////
PlotViewWidget::persistentInfo::persistentInfo()
: isShown(true), color(Qt::color0)
{
	
}
