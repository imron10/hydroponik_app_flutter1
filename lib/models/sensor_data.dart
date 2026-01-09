class SensorData {
  final int? id;
  final double temperature;
  final double humidity;
  final double phLevel;
  final int tdsLevel;
  final DateTime createdAt;

  SensorData({
    this.id,
    required this.temperature,
    required this.humidity,
    required this.phLevel,
    required this.tdsLevel,
    required this.createdAt,
  });

  factory SensorData.fromJson(Map<String, dynamic> json) {
    return SensorData(
      id: json['id'],
      temperature: (json['temperature'] as num).toDouble(),
      humidity: (json['humidity'] as num).toDouble(),
      phLevel: (json['ph_level'] as num).toDouble(),
      tdsLevel: json['tds_level'],
      createdAt: DateTime.parse(json['created_at']),
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'temperature': temperature,
      'humidity': humidity,
      'ph_level': phLevel,
      'tds_level': tdsLevel,
    };
  }
}