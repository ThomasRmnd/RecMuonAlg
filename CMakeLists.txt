PKG(RecMuonAlg

MODULE

FILES

    src/loader/BasicLoader.cpp
    src/loader/Loader.cpp
    src/loader/JointLoader.cpp
    src/loader/cd/CdLRangeFiller.cpp
    src/loader/cd/CdRangeFiller.cpp
    src/loader/cd/CdSRangeFiller.cpp
    src/loader/tt/TtRangeFiller.cpp
    src/loader/wp/WpRangeFiller.cpp
    src/utils/LoadHelper.cpp
    src/utils/TTGeomHelper.cpp
    
DEPENDS

    CalibEvent
    RecEvent

    BufferMemMgrLib
    EvtNavigator
    EDMPath
    GeometryLib
    Identifier
    RecTools

)