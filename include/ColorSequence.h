#ifndef ColorSequence_h__
#define ColorSequence_h__

#include <QColor>
#include <QList>

class ColorSequence
{
public:
	ColorSequence() : m_lastColor(0)
	{
		m_startingSquence << Qt::red << Qt::blue << Qt::darkGreen << Qt::black << Qt::darkMagenta << Qt::darkBlue;
		m_startingSquence << Qt::darkCyan << Qt::darkRed << Qt::magenta;
	}
	QColor getNextColor()
	{
		if(m_lastColor < m_startingSquence.length()) return m_startingSquence[m_lastColor++];
		else
		{

			return QColor(rand()%256, rand()%256, rand()%256);
		}
	}

private:
	int m_lastColor;
	QList<QColor> m_startingSquence;
};

#endif // ColorSequence_h__