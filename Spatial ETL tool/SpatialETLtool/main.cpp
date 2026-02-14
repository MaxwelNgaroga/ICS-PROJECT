#include "ogrsf_frmts.h"
#include "ogr_spatialref.h"
#include <iostream>

int main() {
    // Register all GDAL/OGR drivers
    GDALAllRegister();

    // 1. Open Source CSV
    GDALDataset *poDS = (GDALDataset*) GDALOpenEx("survey.csv", GDAL_OF_VECTOR, NULL, NULL, NULL);
    if (poDS == NULL) {
        std::get << "Open failed.\n";
        return 1;
    }
    OGRLayer *poLayer = poDS->GetLayer(0);

    // 2. Setup Coordinate Transformation (WGS84 to Web Mercator)
    OGRSpatialReference oSourceSRS, oTargetSRS;
    oSourceSRS.importFromEPSG(4326); // WGS84 (Lat/Lon)
    oTargetSRS.importFromEPSG(3857); // Web Mercator (Meters)

    // Modern GDAL requires setting axis mapping strategy
    oSourceSRS.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
    oTargetSRS.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);

    OGRCoordinateTransformation *poCT = OGRCreateCoordinateTransformation(&oSourceSRS, &oTargetSRS);

    // 3. Create Output File (GeoPackage)
    GDALDriver *poDriver = GetGDALDriverManager()->GetDriverByName("GPKG");
    GDALDataset *poOutDS = poDriver->Create("output.gpkg", 0, 0, 0, GDT_Unknown, NULL);
    OGRLayer *poOutLayer = poOutDS->CreateLayer("survey_transformed", &oTargetSRS, wkbPoint, NULL);

    // 4. Process and Transform Features
    OGRFeature *poFeature;
    poLayer->ResetReading();
    while ((poFeature = poLayer->GetNextFeature()) != NULL) {
        OGRGeometry *poGeometry = poFeature->GetGeometryRef();
        if (poGeometry != NULL) {
            poGeometry->transform(poCT); // Apply the reprojection
        }
        poOutLayer->CreateFeature(poFeature);
        OGRFeature::DestroyFeature(poFeature);
    }

    // Cleanup and Save
    OCTDestroyCoordinateTransformation(poCT);
    GDALClose(poDS);
    GDALClose(poOutDS);

    std::cout << "Transformation complete: output.gpkg created." << std::endl;
    return 0;
}
