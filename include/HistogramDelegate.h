#ifndef HISTOGRAMDELEGATE_H
#define HISTOGRAMDELEGATE_H

#include <QItemDelegate>
#include <QPen>
#include <QPainter>
#include <qwt/src/qwt_plot.h>
#include <qwt/src/qwt_plot_histogram.h>
#include <Qwt/src/qwt_plot_curve.h>
#include <Qwt/src/qwt_plot_marker.h>
#include <Qwt/src/qwt_plot_grid.h>

#include "CustomSeriesData.h"

class HistogramDelegate : public QItemDelegate
{
public:
	HistogramDelegate(QObject *parent);
	~HistogramDelegate();

	virtual void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const;
	virtual QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const;

private:
	HistogramData* m_densityData;
	CurveData* m_cumulativeDistribData;

	mutable QwtPlot m_plot;
	mutable QwtPlotHistogram m_densityHist;
	mutable QwtPlotCurve m_cumDistrCurve;
	mutable QwtPlotMarker m_meanMarker;

	QwtPlotGrid m_grid;

	void renderPlot(QPainter *painter, const QStyleOptionViewItem &option, QwtPlot* widget) const;
};

#endif // HISTOGRAMDELEGATE_H
