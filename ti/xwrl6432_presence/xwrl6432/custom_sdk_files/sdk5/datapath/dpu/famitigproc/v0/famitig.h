/*
 * Copyright (C) 2022-24 Texas Instruments Incorporated
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 *
 *   Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in the
 *   documentation and/or other materials provided with the
 *   distribution.
 *
 *   Neither the name of Texas Instruments Incorporated nor the names of
 *   its contributors may be used to endorse or promote products derived
 *   from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */



#ifndef FALSEALARM_MITIG_H_
#define FALSEALARM_MITIG_H_

#define _USE_MATH_DEFINES
#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include <math.h>
#include "define.h"
#include "dpif/dp_error.h"
#include "dpif/dpif_pointcloud.h"
#include <kernel/dpl/SystemP.h>
#include <kernel/dpl/HeapP.h>
#include <common/sys_defs.h>
//#include <alg/gtrack/common/gtrack_int.h>
#include "mpdproc/v1/mpdproc.h"


/** @addtogroup DPU_FAMITIGPROC_ERROR_CODE
 *  Base error code for the famitigProc DPU is defined in the
 *  \include datapath/dpif/dp_error.h
 @{ */

/**
 * @brief   Error Code: Invalid argument
 */
#define DPU_FAMITIGPROC_EINVAL                  (DP_ERRNO_FAMITIG_PROC_BASE-1)

/**
 * @brief   Error Code: Out of memory
 */
#define DPU_FAMITIGPROC_ENOMEM                  (DP_ERRNO_FAMITIG_PROC_BASE-2)

/**
 * @brief   Error Code: Internal error
 */
#define DPU_FAMITIGPROC_EINTERNAL               (DP_ERRNO_FAMITIG_PROC_BASE-3)


/**
 * @brief
 *  Fixed parameters for the false alarm mitigation DPU
 *
 * @details
 *  The structure holds the fixed parameters for the false alarm mitigation (FAM) DPU
 */
typedef struct famitigProc_FixedParameters_t
{
    /*! @brief      Number of frames accumulated for clustering */
    uint8_t numFramesAccumulated;

    /*! @brief      Maximum number of clusters for FAM DPU */
    uint8_t numClusters;

    /*! @brief      Number of frame history of the cluster stored */
    uint8_t numFramesHistoryStored;

    /*! @brief       Number of frames to look back for T1*/
    uint8_t numFramesT1;

    /*! @brief       Number of frames to look back for T2*/
    uint8_t numFramesT2;
}famitigProc_FixedParameters;

/**
 * @brief
 *  dbScan parameters for the false alarm mitigation DPU
 *
 * @details
 *  The structure holds the dbScan parameters for the false alarm mitigation (FAM) DPU
 */
typedef struct famitigProc_DBScanParameters_t
{
    /*! @brief      Epsilon for minimum distance in dBScan */
    float distMin;

    /*! @brief      Points for minimum distance in dBScan */
    uint8_t ptsMin;

    /*! @brief      Epsilon for in between distance in dBScan */
    float distBw;

    /*! @brief      Points for in between distance in dBScan*/
    uint8_t ptsBw;

    /*! @brief      Epsilon for maximum distance in dBScan */
    float distMax;

    /*! @brief      Points for maximum distance in dBScan*/
    uint8_t ptsMax;
}famitigProc_DBScanParameters;


/**
 * @brief
 *  Tunable parameters for the false alarm mitigation DPU
 *
 * @details
 *  The structure holds the Tunable parameters for the false alarm mitigation (FAM) DPU
 */
typedef struct famitigProc_TunableParameters_t
{
    /*! @brief      Epsilon for minimum distance in dBScan */
    float Dist_dBScan_cluster_distmax;

    /*! @brief      Points for minimum distance in dBScan */
    float Dist_dBScan_cluster_distmin;

    /*! @brief      distance for t1 threshold to cross in our logic */
    float t1Threshold;

    /*! @brief      distance for t2 threshold to cross in our logic*/
    float t2Threshold;

    /*! @brief      distance for threshold in cordon off zone */
    float tcordonThreshold;

    /*! @brief      radius of the cordon-off zone*/
    float cordonAreadist;

    /*! @brief      Frames for cordoning the area*/
    uint32_t cordonTempHold;

    /*! @brief      Number of false alarms before cordoning off the area*/
    uint8_t numFalseAlarmsBeforeCordoning;
}famitigProc_TunableParameters;

/**
 * @brief
 *  x,y,z struct for centroid
 *
 * @details
 *  The structure holds the x, y, z regions for the false alarm mitigation (FAM) DPU
 */
typedef struct xyz_t
{
    /*! @brief      x-value of point*/
    float x;

    /*! @brief      y-value of point*/
    float y;

    /*! @brief      z-value of point*/
    float z;
}xyz;

/**
 * @brief
 *  x,y,z struct for centroid temporary along with count, expirationCount
 *
 * @details
 *  The structure holds the temporary cordoned off track regions for the false alarm mitigation (FAM) DPU
 */
typedef struct cordonCentroidTemp_t
{
    /*! @brief      Temporary centroid point*/
    xyz centTemp;

    /*! @brief      Holds the count number of times the false alarms have come*/
    uint8_t countTimes;

    /*! @brief      Its an expiration counter for the temporary holding of cordone off regions*/
    uint16_t cordonTempHold;
}cordonCentroidTemp;


/**
 * @brief
 *  Track structure for the false alarm mitigation DPU
 *
 * @details
 *  The structure holds the Track parameters for the false alarm mitigation (FAM) DPU
 */
typedef struct famitigProc_track_t
{
    /*! @brief      Array to hold Centroid of the track */
    xyz *centroid;

    /*! @brief      Counter for expiration of track */
    uint8_t *expirationCounter;

    /*! @brief      Keeps note of the frame at which cluster orignated */
    uint64_t *frameClusterOrig;

    /*! @brief      Keeps note of number of clusters in the track*/
    uint8_t clusterCount;

    /*! @brief      Holds the SNR of the track */
    float *snrCluster;

    /*! @brief      Array to hold history of each of the track*/
    xyz *frameHistory;

    /*! @brief      Array to hold which of the track is human*/
    uint8_t *flagHuman;

    /*! @brief      Array to hold which counter for each track mentioning which of it is human*/
    uint8_t *flagHumanCounter;

}famitigProc_track;




/**
 * @brief
 *  Track Cordoned structure for the false alarm mitigation DPU
 *
 * @details
 *  The structure holds the cordoned off track regions for the false alarm mitigation (FAM) DPU
 */
typedef struct famitigProc_trackCordoned_t
{
    /*! @brief      Array to hold centroid of the track cordoned*/
    xyz *centroid;

    /*! @brief      Counter for expiration of track cordoned*/
    uint32_t *expirationCounter;

    /*! @brief      Keeps note of number of clusters in the track cordoned*/
    uint8_t clusterCount;

    /*! @brief      Holds the temporary track zones cordoned */
    cordonCentroidTemp *centroidTemp;

    /*! @brief      Holds the count of temporary track zones cordoned*/
    uint8_t clusterCountTemp;

}famitigProc_trackCordoned;

/**
 * @brief
 *  Track Cordoned structure for the false alarm mitigation DPU
 *
 * @details
 *  The structure holds the cordoned off track regions for the false alarm mitigation (FAM) DPU
 */
typedef struct famitigProc_globalVars_t
{
    /*! @brief      Pointer to hold onto accumulated points across frames*/
    DPIF_PointCloudCartesianExt *pointsAccum;

    /*! @brief      Number of points accumulated across frames*/
    uint8_t numpointsAccum;

    /*! @brief      Type of the point is accumulated here*/
    uint8_t *pointAccumType;

    /*! @brief      Keeps note of atleast one major motion point is detected*/
    uint8_t flagMajorDetected;

    /*! @brief      Counter to make sure the major motion point occurs always */
    uint8_t resetCount;

    /*! @brief      Holds the frame number for which major motion points have been present*/
    uint8_t countMajorFrames;

    /*! @brief      Holds the frame number for which major motion points have been present*/
    uint32_t frameCnt;

}famitigProc_globalVars;

/**
 * @brief 
 *  3x3 Matrix Definition
 *
 * @details
 *  The structure describes the 3x3 matrix that can be viewed as an row-wise array OR addressed by individual element.
 */
typedef union {
	float a[9];
	struct
	{
		float e11; float e12; float e13;
		float e21; float e22; float e23;
		float e31; float e32; float e33;
	};
} MATRIX3v3; 

/**
 * @brief 
 *  Cartesian position
 * @details
 *  The structure defines a position in cartesian space
 */
typedef struct
{
    /**  @brief   Target lateral position, m */
    float posX;
    /**  @brief   Targte horizontal position, m */
    float posY;
    /**  @brief   Target vertical position, m */
    float posZ;
} Cartesian_position;

/**
 * @brief 
 *  rotation sincos
 * @details
 *  The structure defines coefficients needed for rotation along X axes
 */
typedef struct rotation_sincos_t
{
    /**  @brief   sine of rotation angle */
    float sinTheta;
    /**  @brief   cosine of rotation angle */
    float cosTheta;
} Rotation_sincos;


/**
 * @brief 
 *  World Transformation parameters
 * @details
 *  The structure defines the transformation from tracking space to world coordinates
 *  in 3D configurations, this transformation is rotation along X axis followed by move along Z axis
 */
typedef struct WorldTransformParams_t{
    /**  @brief   boolean to indicate whether transformation to world coordinates space is required */
    bool transformationRequired;
    /**  @brief   boolean to indicate sensor azimuth tilt angle not equal to zero */
    bool isAzimuthTilted;
    /**  @brief   structure to hold space rotation angle sine and cosine values */
    Rotation_sincos rotX;
    /**  @brief   space vertical move value */
    float offsetZ;
    /**  @brief   structure to hold space rotation angle sine and cosine values */
    MATRIX3v3 rotZX;
    /**  @brief   Boresight azimuthal tilt, negative left, positive right, in degrees */
	float azimTilt;
    /**  @brief   Boresight elevation tilt, negative up, positive down, in degrees. The value of 90 +/-20 degrees will indicate the sensor is ceiling mount */
	float elevTilt;
} WorldTransformParams;

/**
 * @brief 
 *  Scenery Parameters
 *
 * @details
 *  Scenery uses 3-dimensional Cartesian coordinate system <br>
 *  It is expected that the Z=0 plane corresponds to the scene floor <br> 
 *  The X coordinates are left (negative)-right; the Y ccordinates are near-far. <br>
 *  Origin (O) is typically colocated with senor projection to Z=0 plane <br>
 *
 *  - Sensor Position is 3 dimensional coordinate of the sensor <br>
 *    + For example, (0,0,2) will indicate that sensor is directly above the origin at the height of 2m <br>
 *  - Sensor Orientation is sensor's boresight rotation: down tilt (thetta) and azimuthal tilt (not supported) <br>
 *
 */

typedef struct famitigProc_SceneryParams_t
{
    /**  @brief   X dimension (left-right), m */
	float x;
    /**  @brief   Y dimension (near-far), m */
	float y;
    /**  @brief   Z dimension (height), m */
	float z;
    /**  @brief   Boresight azimuthal tilt, negative left, positive right, in degrees */
	float azimTilt;
    /**  @brief   Boresight elevation tilt, negative up, positive down, in degrees. The value of 90 +/-20 degrees will indicate the sensor is ceiling mount */
	float elevTilt;

} famitigProc_SceneryParams;


/**
 * @brief
 *  famitigProc output parameter structure
 *
 * @details
 *  The structure is used to hold the output parameters for famitigProc
 *
 *  \ingroup DPU_FAMITIGPROC_EXTERNAL_DATA_STRUCTURE
 */
typedef struct DPU_famitigProc_OutParams_t
{
    /*! @brief      2-bit motion detection state of "Human/Non-Human" */
    uint8_t         famitig_output;

    /*! @brief      Centroids of cluster/cordoned area */
    xyz             centroid[NUM_CLUSTERS*2];

    /*! @brief      Number of clusters in the track */
    uint8_t         clusterCount;

    /*! @brief      False Alarm Count*/
    uint16_t         falseAlarms;

    /*! @brief      State of the track */
    uint8_t         state[NUM_CLUSTERS*2];
}DPU_famitigProc_OutParams;

/**
 * @brief
 *  famitigProc static configuration
 *
 * @details
 *  The structure is used to hold the static configuration used by famitigProc
 *
 *  \ingroup DPU_FAMITIGPROC_EXTERNAL_DATA_STRUCTURE
 */
typedef struct DPU_famitigProc_StaticConfig_t
{
    /*! @brief      Application level parameters */
    famitigProc_FixedParameters    fixedParams;
    /*! @brief      Application level parameters */
    famitigProc_DBScanParameters   dbScanParams;
    /*! @brief      Application level parameters */
    famitigProc_TunableParameters  tunableParams;
    /*! @brief      Application level parameters */
    famitigProc_track              track;
    /*! @brief      Application level parameters */
    famitigProc_trackCordoned      trackCordoned;
    /*! @brief      Application level parameters */
    famitigProc_globalVars         globalVars;
    /*! @brief      Application level parameters */
    famitigProc_SceneryParams      sceneParams;
}DPU_famitigProc_StaticConfig;

/**
 * @brief
 *  famitigProc DPU Hardware resources
 *
 * @details
 *  famitigProc DPU Hardware resources
 *
 *
 *  \ingroup DPU_FAMITIGPROC_EXTERNAL_DATA_STRUCTURE
 *
 */
typedef struct DPU_famitigProc_HW_Resources_t
{

    /*! @brief      Number of major points*/
    uint8_t                    *numDetMajor;

    /*! @brief      Number of minor points*/
    uint8_t                    *numDetMinor;

    /*! @brief      Detected objects input list - major*/
    DPIF_PointCloudCartesianExt *detObjMajor;

    /*! @brief      Detected objects input list - minor*/
    DPIF_PointCloudCartesianExt *detObjMinor;

    /*! @brief      Detected objects accumulation across frames Major Motion*/
    DPIF_PointCloudCartesianExt *majorMotFrameAccum;

    /*! @brief      Detected objects accumulation across frames Minor Motion*/
    DPIF_PointCloudCartesianExt *minorMotFrameAccum;

} DPU_famitigProc_HW_Resources;

/**
 * @brief
 *  Motion Presence Detection configuration
 *
 * @details
 *  The structure is used to hold all the relevant configuration
 *  which is used to configure famitigProc module
 */
typedef struct DPU_famitigProc_Config_t
{
    /*! @brief      famitigProc static configuration */
    DPU_famitigProc_StaticConfig    staticCfg;

    /*! @brief      Hardware resources */
    DPU_famitigProc_HW_Resources    res;

    /*! @brief      famitigProc dynamic configuration */
    /*@TODO: If needed*/
}DPU_famitigProc_Config;

/**
 * @brief
 *  famitigProc DPU Object
 *
 * @details
 *  The structure is used to hold famitigProc internal data object
 *
 *  \ingroup DPU_FAMITIGPROC_INTERNAL_DATA_STRUCTURE
 */
typedef struct famitigProcObj_t
{
    /*! @brief      famitigProc static configuration */
    DPU_famitigProc_StaticConfig    staticCfg;

    /*! @brief      Hardware resources */
    DPU_famitigProc_HW_Resources    res;
}famitigProcObj;


/**
 * @brief
 *  famitigProc DPU Handle
 *
 *  \ingroup DPU_FAMITIGPROC_EXTERNAL_DATA_STRUCTURE
 */
typedef void* DPU_famitigProc_Handle ;

/*================================================================
               famitigProc DPU exposed APIs
 ================================================================*/

/**
 *  @b Description
 *  @n
 *      The function is famitigProc DPU init function. It allocates memory to store
 *  its internal data object and returns a handle if it executes successfully.
 *
 *  @param[in]  errCode                 Pointer to errCode generates from the API
 *
 *  \ingroup    DPU_FAMITIGPROC_EXTERNAL_FUNCTION
 *
 *  @retval
 *      Success     - valid famitigProc handle
 *  @retval
 *      Error       - NULL
 */
DPU_famitigProc_Handle DPU_famitigProc_init (int32_t*    errCode);

/**
 *  @b Description
 *  @n
 *      The function is famitigProc DPU config function.
 *
 *  @pre    DPU_famitigProc_init() has been called
 *
 *  @param[in]  handle                  famitigProc DPU handle
 *  @param[in]  pConfigIn               Pointer to famitigProc configuration data structure
 *
 *  \ingroup    DPU_FAMITIGPROC_EXTERNAL_FUNCTION
 *
 *  @retval
 *      Success     - 0
 *  @retval
 *      Error       - <0
 */
int32_t DPU_famitigProc_config
(
    DPU_famitigProc_Handle  handle,
    DPU_famitigProc_Config  *pConfigIn
);

/**
 *  @b Description
 *  @n
 *      The function is famitigProc DPU process function.
 *
 *  @pre    DPU_famitigProc_init() has been called
 *
 *  @param[in]  handle                  famitigProc DPU handle
 *  @param[in]  outParams               DPU output parameters
 *
 *  \ingroup    DPU_FAMITIGPROC_EXTERNAL_FUNCTION
 *
 *  @retval
 *      Success     - 0
 *  @retval
 *      Error       - <0
 */
int32_t DPU_famitigProc_process
(
    DPU_famitigProc_Handle      handle,
    DPU_famitigProc_OutParams   *outParams,
    uint32_t                    frameCounter,
    DPIF_PointCloudCartesianExt *cfarDetObjOut
);

/**
 *  @b Description
 *  @n
 *      The function is famitigProc DPU deinit function.
 *
 *  @pre    DPU_famitigProcc_init() has been called
 *
 *  @param[in]  handle                  famitigProc DPU handle
 *
 *  \ingroup    DPU_famitigProc_EXTERNAL_FUNCTION
 *
 *  @retval
 *      Success     - 0
 *  @retval
 *      Error       - <0
 */
int32_t DPU_famitigProc_deinit
(
    DPU_famitigProc_Handle handle
);

/**
 *  @b Description
 *  @n
 *      Marks each virtual zone in mpdProcObj as having a possible/confirmed human
 *  present based on whether a famitig cluster centroid falls inside that zone's
 *  boundaries.
 *
 *  @param[in]  mpdProcObj      MpdProc DPU internal object
 *  @param[out] zonesLocal      Per-zone human-presence flags, sized MAX_ZONES
 *  @param[in]  famOutput       famitigProc DPU output for the current frame
 */
void assignFamClustersToZones(
    MPDProcObj         *mpdProcObj,
    motionTrackerLocal *zonesLocal,
    DPU_famitigProc_OutParams *famOutput);

/**
 *  @b Description
 *  @n
 *      Advances each zone's presence state machine based on the human-presence
 *  flags computed by assignFamClustersToZones().
 *
 *  @param[in]  mpdProcObj      MpdProc DPU internal object
 *  @param[in]  zonesLocal      Per-zone human-presence flags, sized MAX_ZONES
 */
void stateMachineFamMode(
    MPDProcObj         *mpdProcObj,
    motionTrackerLocal *zonesLocal);

void fillZonesFamMode(
    MPDProcObj         *mpdProcObj,
    DPU_MpdProc_OutParams outParmsMpdproc);

#endif

