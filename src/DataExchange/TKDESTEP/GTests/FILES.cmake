# Test source files for TKDESTEP
set(OCCT_TKDESTEP_GTests_FILES_LOCATION "${CMAKE_CURRENT_LIST_DIR}")

set(OCCT_TKDESTEP_GTests_FILES
    APIHeaderSection_MakeHeader_Test.cxx
    DESTEP_Provider_Test.cxx
    DESTEP_Provider_Storage_Test.cxx
    STEPConstruct_RenderingProperties_Test.cxx
    STEPCAFControl_GDTProperty_Test.cxx
    STEPCAFControl_Writer_Test.cxx
    STEPCAFControl_Reader_Test.cxx
    StepVisual_DraughtingModel_Test.cxx
    STEPControl_ActorRead_Test.cxx
    RWStepDimTol_RWRunoutZoneDefinition_Test.cxx
    RWStepShape_RWMeasureQualification_Test.cxx
    StepData_Field_Test.cxx
    StepData_StepReaderData_Test.cxx
    StepData_StepWriter_Test.cxx
    StepTidy_BaseTestFixture.pxx
    StepTidy_Axis2Placement3dReducer_Test.cxx
    StepTidy_CartesianPointReducer_Test.cxx
    StepTidy_CircleReducer_Test.cxx
    StepTidy_DirectionReducer_Test.cxx
    StepTidy_LineReducer_Test.cxx
    StepTidy_PlaneReducer_Test.cxx
    StepTidy_Merger_Test.cxx
    StepTidy_VectorReducer_Test.cxx
    StepShape_OrientedEdge_Test.cxx
    StepToGeom_Test.cxx
    StepToTopoDS_TranslateFace_Test.cxx
    StepTransientReplacements_Test.cxx
    STEPCAFControl_Controller_Test.cxx
    STEPCAFControl_Dimension_Test.cxx
    StepAP214_ExternallyDefinedGeneralProperty_Test.cxx
    StepAP214_UnequalTolerance_Test.cxx
  STEPCAFControl_Datum_Test.cxx
  STEPCAFControl_Placeholder_Test.cxx
)
