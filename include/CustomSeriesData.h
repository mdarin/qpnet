#ifndef CustomSeriesData_h__
#define CustomSeriesData_h__

#include <Qwt/src/qwt_series_data.h>
#include "StatisticsTypes.h"

template<typename T>
class SeriesData : public QwtSeriesData<T>
{
public:
	SeriesData() : m_inited(false) {}
	void setData(THistogram h)
	{
		m_h = h;
		if(m_h.size() >= 2) m_width = m_h[1].first - m_h[0].first;
		else m_width = 1.0f;

		d_boundingRect = QRectF();
		m_inited = true;
	}

	size_t size() const
	{
		if(m_inited) return m_h.size();
		return 0;
	}

	T sample( size_t i ) const
	{//��� ������� ������������ ���������������� ��� ����� ������ ����������
	}

	QRectF boundingRect() const
	{
		if(!m_inited) return QRectF();
		if (!d_boundingRect.isValid()) d_boundingRect = qwtBoundingRect(*this);
		return d_boundingRect;
	}


private:
	THistogram m_h;
	double m_width;
	mutable bool m_inited;
   	mutable QRectF d_boundingRect;
};

template <>
inline QwtIntervalSample SeriesData<QwtIntervalSample>::sample(size_t i) const
{
	double val = m_h[i].second;
	double start = m_h[i].first;
	return QwtIntervalSample(val, start, start+m_width);
}

template <>
inline QPointF SeriesData<QPointF>::sample(size_t i) const
{
	return QPointF(m_h[i].first, m_h[i].second);
}

template <>
inline QRectF SeriesData<QPointF>::boundingRect() const
{
	if(!m_inited) return QRectF();
	if (!d_boundingRect.isValid()) d_boundingRect = QRectF(m_h.front().first, 0.0f, m_h.back().first-m_h.front().first, 1.0f);
	return d_boundingRect;
}

typedef SeriesData<QwtIntervalSample> HistogramData;
typedef SeriesData<QPointF> CurveData;

#endif // CustomSeriesData_h__
