class PlantPreset {
  final int id;
  final String plantName;
  final double phMin;
  final double phMax;
  final int tdsMin;
  final int tdsMax;
  final double tempOptimal;
  final double humidityOptimal;

  PlantPreset({
    required this.id,
    required this.plantName,
    required this.phMin,
    required this.phMax,
    required this.tdsMin,
    required this.tdsMax,
    required this.tempOptimal,
    required this.humidityOptimal,
  });

  factory PlantPreset.fromJson(Map<String, dynamic> json) {
    return PlantPreset(
      id: json['id'],
      plantName: json['plant_name'],
      phMin: (json['ph_min'] as num).toDouble(),
      phMax: (json['ph_max'] as num).toDouble(),
      tdsMin: json['tds_min'],
      tdsMax: json['tds_max'],
      tempOptimal: (json['temp_optimal'] as num).toDouble(),
      humidityOptimal: (json['humidity_optimal'] as num).toDouble(),
    );
  }
}