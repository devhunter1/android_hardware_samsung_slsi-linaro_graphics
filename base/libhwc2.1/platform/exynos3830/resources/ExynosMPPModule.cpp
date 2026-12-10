/*
 * Copyright (C) 2012 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "ExynosMPPModule.h"
#include "ExynosHWCDebug.h"
#include "ExynosResourceManager.h"
#include "ExynosVirtualDisplay.h"

ExynosMPPModule::ExynosMPPModule(uint32_t physicalType, uint32_t logicalType, const char *name,
        uint32_t physicalIndex, uint32_t logicalIndex, uint32_t preAssignInfo, uint32_t mppType)
    : ExynosMPP(physicalType, logicalType, name, physicalIndex, logicalIndex, preAssignInfo, mppType)
{
    if (mPhysicalType == MPP_MSC && mMaxSrcLayerNum > 1)
        mNeedSolidColorLayer = false;
}

ExynosMPPModule::~ExynosMPPModule()
{
}

uint32_t ExynosMPPModule::getSrcXOffsetAlign(struct exynos_image &src)
{
    uint32_t idx = getRestrictionClassification(src);
    return mSrcSizeRestrictions[idx].cropXAlign;
}

uint32_t ExynosMPPModule::getSrcMaxBlendingNum(struct exynos_image __unused &src, struct exynos_image __unused &dst)
{
    if (mLogicalType == MPP_LOGICAL_MSC_COMBO)
        return mMaxSrcLayerNum - 1;

    return mMaxSrcLayerNum;
}

bool ExynosMPPModule::hasEnoughCapa(DisplayInfo &display, struct exynos_image &src, struct exynos_image &dst, float totalUsedCapa)
{
    bool ret = ExynosMPP::hasEnoughCapa(display, src, dst, totalUsedCapa);

    if (!ret) {
        if ((mLogicalType == MPP_LOGICAL_MSC ||
            mLogicalType == MPP_LOGICAL_MSC_COMBO) &&
            getDrmMode(src.usageFlags) != NO_DRM) {
            return true;
        }
    }

    return ret;
}

bool ExynosMPPModule::isSrcFormatSupported(struct exynos_image &src)
{
    if ((mLogicalType == MPP_LOGICAL_MSC_COMBO) &&
            (mPreAssignDisplayInfo & HWC_DISPLAY_VIRTUAL_BIT)) {

        if (getDrmMode(src.usageFlags) == NO_DRM) return false;

    }
    return ExynosMPP::isSrcFormatSupported(src);
}

int64_t ExynosMPPModule::isSupported(DisplayInfo &display, struct exynos_image &src, struct exynos_image &dst)
{
    int64_t ret = ExynosMPP::isSupported(display, src, dst);

    if (mMPPType != MPP_TYPE_M2M ||
        (ret != -(int64_t)eMPPExceedCanvasWidth && ret != -(int64_t)eMPPExceedCanvasHeight))
        return ret;

    /*
     * The canvas check runs against mAssignedDisplayInfo, which is still reset while
     * the MPP is being picked, so it rejects every layer for MSC. Check against the
     * display the layer is placed on instead. It is the last check, so everything
     * else already passed.
     */
    if (dst.x + dst.w > pixel_align(display.xres, getDstStrideAlignment(dst.exynosFormat.halFormat())))
        return -eMPPExceedCanvasWidth;
    if (dst.y + dst.h > pixel_align(display.yres, GET_M2M_DST_ALIGN(dst.exynosFormat.halFormat())))
        return -eMPPExceedCanvasHeight;

    return NO_ERROR;
}
