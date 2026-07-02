/*
 * @file    cCalcSmoothing.cpp
 * @brief   デジタル標高モデルを平滑化するプログラム
 *
 * @author  荒木　光一 (Kouichi Araki)
 * @date    2026/07/01
 *
 * @copyright Copyright (c) 2026 五大開発株式会社. All rights reserved.
 * @license   This project is licensed under the MIT License.
 */
#include "cCalcSmoothing.h"

// コンストラクタとデストラクタ
cCalcSmoothing::cCalcSmoothing(int iSizeX, int iSizeY, float fNoData, float fDistance, int iGaussianSize, float fGaussianSigma)
{
	m_iSizeX = iSizeX;
	m_iSizeY = iSizeY;
	m_fNoData = fNoData;
	m_fDistance = fDistance;
	m_iGaussianSize = iGaussianSize;
	m_fGaussianSigma = fGaussianSigma;
}
cCalcSmoothing::~cCalcSmoothing()
{
}

void cCalcSmoothing::CreateGaussianFilter(float** ppfGaussian)
{
	float fDistMatX, fDistMatY, fTmp;
	for (int i = 0; i < m_iGaussianSize; ++i) {
		for (int j = 0; j < m_iGaussianSize; ++j) {

			fDistMatX = (float)fabs(m_iGaussianSize / 2 - j) * m_fDistance;
			fDistMatY = (float)fabs(m_iGaussianSize / 2 - i) * m_fDistance;
			fTmp = sqrtf((fDistMatX * fDistMatX) + (fDistMatY * fDistMatY));
			ppfGaussian[i][j] = (float)(1. / sqrt(2. * static_cast<float>(M_PI)))
				* exp(-1 * ((fTmp * fTmp) / (2 * m_fGaussianSigma * m_fGaussianSigma)));
		}
	}

	float fAlpha = (float)1. / ppfGaussian[m_iGaussianSize / 2][m_iGaussianSize / 2];
	for (int i = 0; i < m_iGaussianSize; ++i) {
		for (int j = 0; j < m_iGaussianSize; ++j)
			ppfGaussian[i][j] *= fAlpha;
	}
}

float cCalcSmoothing::CalcSmoothing(float** pfInMat, int iCalIndex, float** ppfGaussian, float fSumWeight)
{
	bool bIsNoData = false;
	float fRet;
	float fSumSmooth = 0.;
	
	for (int i = 0; i < m_iGaussianSize; ++i) {
		for (int j = 0; j < m_iGaussianSize; ++j) {

			// 平滑化の入力データにNoDataがある場合は、Nodataを返す
			if (std::fabs(pfInMat[i][iCalIndex - m_iGaussianSize / 2 + j] - m_fNoData) <= std::numeric_limits<float>::epsilon()) {
				bIsNoData = true;
				break;
			}
			else // 平滑化の計算
				fSumSmooth += pfInMat[i][iCalIndex - m_iGaussianSize / 2 + j] * ppfGaussian[i][j];
		}

		if (true == bIsNoData)
			break;
	}

	// NoData値が含まれている場合はNoDataを返す
	if (true == bIsNoData)
		fRet = m_fNoData;
	else
		fRet = fSumSmooth / fSumWeight;
	
	return fRet;
}

void cCalcSmoothing::CalculateSmoothing(GDALDataset* pInTif, float** ppfRetMat)
{
	// ガウシアンフィルタの作成（m_iGaussianSize x m_iGaussianSize のfloat型2次元配列）
	float** ppfGaussian = (float**)calloc(m_iGaussianSize, sizeof(float*));
	if (ppfGaussian == NULL) {
		std::cerr << "メモリ確保に失敗しました (fGaussian)" << std::endl;
		return;
	}

	for (int i = 0; i < m_iGaussianSize; ++i) {

		ppfGaussian[i] = (float*)calloc(m_iGaussianSize, sizeof(float));
		if (ppfGaussian[i] == NULL) {
			std::cerr << "メモリ確保に失敗しました (fGaussian[" << i << "[%d])" << std::endl;
			for (int j = 0; j < i; ++j)
				free(ppfGaussian[j]);
			free(ppfGaussian);
			return;
		}
	}
	CreateGaussianFilter(ppfGaussian);

	// ガウシアンフィルタの重みの合計を計算
	float fSumWeight = 0;
	for (int i = 0; i < m_iGaussianSize; ++i) {
		for (int j = 0; j < m_iGaussianSize; ++j)
			fSumWeight += ppfGaussian[i][j];
	}

	// 平滑化の計算結果の配列を一旦NoDataで埋める
	for (int i = 0; i < m_iSizeY; ++i) {
		for (int j = 0; j < m_iSizeX; ++j)
			ppfRetMat[i][j] = m_fNoData;
	}

	// GeoTIFFのデータのバッファ
	float** ppfInMat = (float**)CPLMalloc(sizeof(float*) * m_iGaussianSize);
	for (int i = 0; i < m_iGaussianSize; ++i)
		ppfInMat[i] = (float*)CPLMalloc(sizeof(float) * m_iSizeX);

	// 先頭からm_iGaussianSize-1行分を読み込む
	for (int i = 0; i < m_iGaussianSize - 1; ++i)
		pInTif->GetRasterBand(1)->RasterIO(GF_Read, 0, 0, m_iSizeX, 1, ppfInMat[i], m_iSizeX, 1, GDT_Float32, 0, 0);

	for (int iInTifRowIndex = m_iGaussianSize - 1; iInTifRowIndex < m_iSizeY; ++iInTifRowIndex) {
		
		// 次の行を読み込む
		pInTif->GetRasterBand(1)->RasterIO(GF_Read, 0, iInTifRowIndex, m_iSizeX, 1, ppfInMat[m_iGaussianSize - 1], m_iSizeX, 1, GDT_Float32, 0, 0);

		int iOutputRowIndex = iInTifRowIndex - m_iGaussianSize / 2;
//#pragma omp parallel for schedule(static)
		for (int iOutputColIndex = m_iGaussianSize / 2; iOutputColIndex < (m_iSizeX - 1) - m_iGaussianSize / 2; ++iOutputColIndex) {
			
			// 平滑化の計算
			if (std::fabs(ppfInMat[m_iGaussianSize / 2][iOutputColIndex] - m_fNoData) > std::numeric_limits<float>::epsilon())
				ppfRetMat[iOutputRowIndex][iOutputColIndex] = CalcSmoothing(ppfInMat, iOutputColIndex, ppfGaussian, fSumWeight);
		}

		// pfInMatの各行を1行ずつ上にスライド
		for (int i = 0; i < m_iGaussianSize - 1; ++i)
			std::memcpy(ppfInMat[i], ppfInMat[i + 1], sizeof(float) * m_iSizeX);
	}
	
	// メモリ解放
	for (int i = 0; i < m_iGaussianSize; ++i) CPLFree(ppfInMat[i]);
	CPLFree(ppfInMat);
	for (int i = 0; i < m_iGaussianSize; ++i) free(ppfGaussian[i]);
	free(ppfGaussian);
}
