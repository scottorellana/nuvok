// "Guardar y reenviar" para el SOS de OTRAS personas.
//
// El problema real: hoy un SOS solo llega a quien esté en rango en ese
// instante. Si el rescatista pasa por la zona diez minutos después, nunca se
// entera. Cada teléfono con Nuvok puede ser un mensajero: guarda el SOS que
// oyó y se lo entrega a quien aparezca luego.
//
// Decisiones deliberadas:
// - SOLO se lleva el SOS (y su cancelación). El chat de otros es privado y
//   no justifica ocupar memoria ni aire ajeno; el SOS es público por diseño
//   y es cuestión de vida.
// - Caduca: un SOS de hace horas confunde más de lo que ayuda.
// - Acotado: un teléfono en emergencia no puede quedarse sin memoria.
// - Una cancelación del mismo remitente descarta su SOS: si ya está a salvo,
//   seguir propagando su grito es dañino.
import 'dart:typed_data';

import 'mesh_envelope.dart';
import 'sos_auth.dart';

class CarriedMessage {
  CarriedMessage({
    required this.msgId,
    required this.senderId,
    required this.commitment,
    required this.type,
    required this.bytes,
    required this.heardAt,
  });

  final int msgId;
  final String senderId;

  /// Huella del SOS al que pertenece; null si llegó sin ella.
  final String? commitment;
  final MeshType type;
  final Uint8List bytes;
  final DateTime heardAt;
}

class SosCarry {
  SosCarry({DateTime Function()? clock}) : _clock = clock ?? DateTime.now;

  final DateTime Function() _clock;

  /// Cuánto tiempo tiene sentido seguir repartiendo un SOS ajeno.
  static const Duration ttl = Duration(minutes: 30);

  /// Tope de mensajes en tránsito (memoria acotada en gama baja).
  static const int maxCarried = 20;

  final List<CarriedMessage> _carried = [];

  /// Mensajes vigentes (los caducados se descartan al consultarlos).
  List<CarriedMessage> get pending {
    final now = _clock();
    _carried.removeWhere((m) => now.difference(m.heardAt) > ttl);
    return List.unmodifiable(_carried);
  }

  /// Huellas de SOS ya cancelados, para no volver a cargar una copia atrasada.
  /// Entrar aquí exige el secreto, que nunca se usa en otro SOS.
  final Set<String> _closed = {};
  static const int _maxClosed = 100;

  /// Ofrece un sobre ajeno recién oído. Decide solo si vale la pena llevarlo.
  void offer(MeshEnvelope env) {
    // Una cancelación no se lleva: se usa para DEJAR de llevar, y solo el SOS
    // que abrió ese secreto. Soltar el de alguien que ya quedó fuera de rango
    // es irreversible: el rescatista que pase después no lo recibe.
    if (env.type == MeshType.sosCancel) {
      final secret = emergencyStringField(env.payload, sosSecretKey);
      if (secret == null) return;
      _carried.removeWhere((m) =>
          m.senderId == env.senderId &&
          sosCancelIsAuthentic(commitment: m.commitment, secret: secret));
      if (_closed.length >= _maxClosed) _closed.remove(_closed.first);
      _closed.add(sosCommitmentFor(secret));
      return;
    }
    if (env.type != MeshType.sos) return;
    final commitment = emergencyStringField(env.payload, sosCommitmentKey);
    if (_closed.contains(commitment)) return;
    if (_carried.any((m) => m.msgId == env.msgId)) return;

    _carried.add(CarriedMessage(
      msgId: env.msgId,
      senderId: env.senderId,
      commitment: commitment,
      type: env.type,
      bytes: env.encode(),
      heardAt: _clock(),
    ));
    // Si desborda, se sueltan los más viejos: el SOS reciente es el que más
    // probablemente sigue sin atender.
    while (_carried.length > maxCarried) {
      _carried.removeAt(0);
    }
  }

  /// Datagramas a reenviar cuando aparece un vecino nuevo.
  List<Uint8List> datagramsToForward() =>
      [for (final m in pending) m.bytes];

  void clear() => _carried.clear();
}
