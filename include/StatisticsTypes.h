#ifndef StatisticsTypes_h__
#define StatisticsTypes_h__

#include <QMetaType>
#include <boost/range/iterator_range.hpp>

typedef boost::iterator_range<std::vector<std::pair<double, double> >::iterator > THistogram; 
Q_DECLARE_METATYPE(THistogram);

#endif // StatisticsTypes_h__
