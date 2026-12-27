// GPS location for the offline map. Wraps geolocator with clear, Spanish
// error states so the map UI can guide the user (services off, permission
// denied) instead of failing silently. Works fully offline — GPS needs no
// internet, only the device's own location hardware.
import 'package:flutter/foundation.dart';
import 'package:geolocator/geolocator.dart';

enum LocationStatus {
  ok,
  servicesDisabled,
  permissionDenied,
  permissionDeniedForever,
  unavailable,
}

class LocationResult {
  LocationResult(this.status, [this.position]);
  final LocationStatus status;
  final Position? position;

  bool get isOk => status == LocationStatus.ok && position != null;

  /// A user-facing message in Spanish for non-ok states.
  String get message {
    switch (status) {
      case LocationStatus.servicesDisabled:
        return 'La ubicación (GPS) está apagada en el dispositivo. '
            'Actívala en los ajustes del sistema.';
      case LocationStatus.permissionDenied:
        return 'Permiso de ubicación denegado. Concédelo para verte en '
            'el mapa.';
      case LocationStatus.permissionDeniedForever:
        return 'El permiso de ubicación está bloqueado. Actívalo a mano en '
            'los ajustes del sistema para esta app.';
      case LocationStatus.unavailable:
        return 'No se pudo obtener la ubicación en este dispositivo.';
      case LocationStatus.ok:
        return '';
    }
  }
}

class LocationService {
  /// Ensures location services are on and permission is granted, prompting
  /// the user if needed. Returns the resolved status.
  ///
  /// Nunca lanza. Linux no tiene lector de ubicación, y Android y iPhone lanzan
  /// si ya hay un diálogo de permiso abierto; un SOS no puede perderse por eso.
  static Future<LocationStatus> ensurePermission() async {
    try {
      return await _ensurePermission();
    } catch (_) {
      return LocationStatus.unavailable;
    }
  }

  static Future<LocationStatus> _ensurePermission() async {
    if (!await Geolocator.isLocationServiceEnabled()) {
      return LocationStatus.servicesDisabled;
    }
    var permission = await Geolocator.checkPermission();
    if (permission == LocationPermission.denied) {
      permission = await Geolocator.requestPermission();
    }
    switch (permission) {
      case LocationPermission.denied:
        return LocationStatus.permissionDenied;
      case LocationPermission.deniedForever:
        return LocationStatus.permissionDeniedForever;
      case LocationPermission.whileInUse:
      case LocationPermission.always:
        return LocationStatus.ok;
      case LocationPermission.unableToDetermine:
        return LocationStatus.unavailable;
    }
  }

  /// ¿Tenemos ya el permiso, sin PEDIRLO?
  ///
  /// El indicador de preparación pregunta esto en frío: sacar el diálogo del
  /// sistema mientras alguien mira su lista de preparación sería justo el tipo
  /// de interrupción que enseña a decir "no" por reflejo — y ese "no" es el
  /// que luego deja el SOS sin coordenadas.
  static Future<bool> hasPermission() async {
    final override = debugHasPermission;
    if (override != null) return override();
    try {
      if (!await Geolocator.isLocationServiceEnabled()) return false;
      final p = await Geolocator.checkPermission();
      return p == LocationPermission.always ||
          p == LocationPermission.whileInUse;
    } catch (_) {
      return false;
    }
  }

  @visibleForTesting
  static Future<bool> Function()? debugHasPermission;

  /// Costura de pruebas: permite simular permiso denegado o un GPS que no
  /// fija, que son los casos donde el SOS sale sin coordenadas.
  @visibleForTesting
  static Future<LocationResult> Function()? debugCurrent;

  /// One-shot high-accuracy fix.
  static Future<LocationResult> current() async {
    final override = debugCurrent;
    if (override != null) return override();
    return _current();
  }

  static Future<LocationResult> _current() async {
    final status = await ensurePermission();
    if (status != LocationStatus.ok) return LocationResult(status);
    try {
      final pos = await Geolocator.getCurrentPosition(
        locationSettings: const LocationSettings(
          accuracy: LocationAccuracy.high,
          timeLimit: Duration(seconds: 15),
        ),
      );
      return LocationResult(LocationStatus.ok, pos);
    } catch (_) {
      return LocationResult(LocationStatus.unavailable);
    }
  }

  /// Continuous position stream for follow mode. Emits whenever the device
  /// moves more than [distanceFilterMeters].
  static Stream<Position> stream({int distanceFilterMeters = 5}) {
    return Geolocator.getPositionStream(
      locationSettings: LocationSettings(
        accuracy: LocationAccuracy.high,
        distanceFilter: distanceFilterMeters,
      ),
    );
  }

  /// Straight-line distance in meters between two points.
  static double distanceMeters(
      double lat1, double lon1, double lat2, double lon2) {
    return Geolocator.distanceBetween(lat1, lon1, lat2, lon2);
  }

  /// Initial compass bearing (degrees) from point 1 toward point 2.
  static double bearing(double lat1, double lon1, double lat2, double lon2) {
    return Geolocator.bearingBetween(lat1, lon1, lat2, lon2);
  }
}

/// Posición sintética para pruebas: construir un Position real exige una
/// docena de campos que no aportan nada al caso bajo prueba.
@visibleForTesting
Position debugPosition({required double lat, required double lon}) => Position(
      latitude: lat,
      longitude: lon,
      timestamp: DateTime.fromMillisecondsSinceEpoch(0),
      accuracy: 5,
      altitude: 0,
      altitudeAccuracy: 0,
      heading: 0,
      headingAccuracy: 0,
      speed: 0,
      speedAccuracy: 0,
    );
