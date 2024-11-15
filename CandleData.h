#ifndef CANDLEDATA_H
#define CANDLEDATA_H

#include <QDateTime>

struct CandleData
{
    // start time of candle. we omit end time because by contract, the end time is the moment before the next candle time in the current timeframe
    QDateTime candleOpenTime;
    double openPrice;
    double highestPrice;
    double lowestPrice;
    double closePrice;
    // base currency traded volume during this candle
    double baseVolume;
    double quoteVolume;
};

//// Function to calculate EMA
//QList<double> calculateEMA(const QList<Candle>& candles, int period) {
//    QList<double> closePrices;
//    for (const auto& candle : candles) {
//        closePrices.append(candle.close); // We only need the close prices
//    }

//    int totalCandles = closePrices.size();
//    int startIdx = 0;  // Starting index for the calculation
//    int endIdx = totalCandles - 1;  // Last index for the calculation
//    int outBeg = 0;   // Output for the beginning index of the results
//    int outNbElement = 0;  // Output for the number of elements in the output array

//    // Allocate output buffer for EMA result
//    double* outEMA = new double[totalCandles];

//    // Call the TA-Lib EMA function
//    TA_RetCode retCode = TA_EMA(
//        startIdx,          // int startIdx: Starting index for the input data
//        endIdx,            // int endIdx: Ending index for the input data
//        closePrices.data(), // const double inReal[]: Input array of close prices
//        period,            // int optInTimePeriod: Number of periods for the EMA
//        &outBeg,           // int* outBegIdx: Where the EMA starts in the output
//        &outNbElement,     // int* outNbElement: Number of output elements
//        outEMA             // double outReal[]: Output array for EMA values
//        );

//    // Check if the calculation was successful
//    if (retCode != TA_SUCCESS) {
//        qWarning() << "Error calculating EMA";
//        delete[] outEMA;
//        return QList<double>();
//    }

//    // Convert the output to a QList and return
//    QList<double> emaValues;
//    for (int i = 0; i < outNbElement; ++i) {
//        emaValues.append(outEMA[i]);
//    }

//    delete[] outEMA;
//    return emaValues;
//}

#endif // CANDLEDATA_H
