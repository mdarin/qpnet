#include "HistogramDelegate.h"
#include "StatisticsModel.h"

HistogramDelegate::HistogramDelegate(QObject *parent)
: QItemDelegate(parent)
{
	//гистограмма 
	m_densityData = new HistogramData;
	m_densityHist.setData(m_densityData);
	m_densityHist.attach(&m_plot);
	//распределение вероятности
	m_cumulativeDistribData = new CurveData;
	m_cumDistrCurve.setData(m_cumulativeDistribData);
	m_cumDistrCurve.attach(&m_plot);
	//среднее значение
	m_meanMarker.setLineStyle(QwtPlotMarker::VLine);
	QPen pen = m_meanMarker.linePen();
	pen.setWidth(2);
	m_meanMarker.setLinePen(pen);
	m_meanMarker.attach(&m_plot);
	//линии сетки
	m_grid.enableY(true);
	m_grid.enableX(false);
	m_grid.setPen(Qt::darkGray, 1.0f, Qt::DotLine);
	m_grid.attach(&m_plot);

	m_plot.setAxisMaxMajor(QwtPlot::yLeft, 2);
}

HistogramDelegate::~HistogramDelegate()
{

}

void HistogramDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
	if(!index.parent().isValid())
	{// для разделов сделаем шрифт жирным
		QStyleOptionViewItem opt(option);
		opt.font.setBold(true);
		QItemDelegate::paint(painter, opt, index);
	}
	else if(index.column() == 6)
	{
		StatisticsSettings settings = index.data(StatisticsModel::SettingsRole).value<StatisticsSettings>();
		
		m_densityHist.setVisible(settings.collectProbabilityDensity);
		//автоматический масштаб для функции распределения включён только если не отображается гистограмма
		m_cumDistrCurve.setItemAttribute(QwtPlotItem::AutoScale, !settings.collectProbabilityDensity);
		if(settings.collectProbabilityDensity)m_densityData->setData(index.data(StatisticsModel::ProbabilityDensityRole).value<THistogram>());
		
		m_cumDistrCurve.setVisible(settings.collectCumulativeDistribution);
		if(settings.collectCumulativeDistribution)
		{
			m_cumulativeDistribData->setData(index.data(StatisticsModel::CumulativeDistributionRole).value<THistogram>());
			//если включена функция распределения, установим вертикальный интервал от 0 до 1
			m_plot.setAxisScale(QwtPlot::yLeft, 0.0f, 1.0f);
		}
		else
		{
			//если функция распределения отключена, интервал по вертикали автоматический
			m_plot.setAxisAutoScale(QwtPlot::yLeft, true);
		}
		
		m_meanMarker.setXValue(index.data(StatisticsModel::MeanRole).toDouble());
		m_plot.replot();
		
		renderPlot(painter, option, &m_plot);
	}
	else QItemDelegate::paint(painter, option, index);
}

QSize HistogramDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
	if(index.column() == 6) return QSize(0, 65)/*m_plot.minimumSizeHint()*/;
	else return QItemDelegate::sizeHint(option, index);
}

void HistogramDelegate::renderPlot(QPainter * painter, const QStyleOptionViewItem &option, QwtPlot* widget) const
{
	QPaintDevice* original_pdev_ptr = painter->device();
	widget->setGeometry(option.rect);
	painter->end(); 
	widget->render(painter->device(), QPoint(option.rect.x(), option.rect.y()), QRegion(0, 0, option.rect.width(), option.rect.height()));
	painter->begin(original_pdev_ptr);
}
