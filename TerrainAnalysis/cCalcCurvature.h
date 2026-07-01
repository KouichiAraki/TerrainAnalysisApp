#pragma once
#include <iostream>
#include <limits>
#include <math.h>
#include <gdal_priv.h>
#include <cpl_conv.h>
#include "cCalcSlope.h"

class cCalcCurvature : public cCalcSlope
{
public:
	// 曲率の計算方法
	enum class CurvatureCalcMethod {
		DEFAULT
	};

	// コンストラクタとデストラクタ
	cCalcCurvature(int iSizeX, int iSizeY, float fNoData, int iCalcMethod, float fDistance);
	~cCalcCurvature();
	// GeoTIFFを3行分のバッファで読み込みながら、曲率を計算
	void CalculateCurvature(GDALDataset* pInTif, float** ppfRetMat);

private:
	// 指定した計算方法で曲率を計算
	float CalcCurvatureMethod(float* pfPrev, float* pfCurr, float* pfNext, int j);
};
