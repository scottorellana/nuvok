// Quién puede apagar un SOS.
//
// El canal de emergencia es deliberadamente abierto: va en claro y con una
// clave de ceros para que CUALQUIER Nuvok al alcance oiga un grito de auxilio
// aunque no comparta canal con la víctima. Esa apertura es correcta para
// OÍR — y era un agujero para CALLAR.
//
// El senderId viaja en claro en la cabecera de cada SOS. Cualquiera que lo
// oiga puede reemitir un sobre `sosCancel` con ese mismo senderId: en cada
// receptor, el SOS de esa persona desaparece del mapa, la alarma se calla y
// el mensaje guardado para store-and-forward se descarta. La víctima no tiene
// forma de notarlo: su teléfono sigue emitiendo cada 60 s creyendo que grita.
//
// La solución no necesita un par de claves ni cambiar el modelo de identidad:
// quien inicia un SOS se guarda un secreto y publica solo su HUELLA. Para
// cancelar, revela el secreto. Verificar es comparar una huella; falsificar
// exige invertir SHA-256. Un tercero que ha oído mil SOS sigue sin poder
// apagar ninguno.
import 'dart:convert';
import 'dart:math';
import 'dart:typed_data';

import 'package:crypto/crypto.dart';

/// Clave del payload donde viaja la huella del secreto, en el SOS.
const sosCommitmentKey = 'cx';

/// Clave del payload donde viaja el secreto revelado, en la cancelación.
const sosSecretKey = 'cs';

/// 16 bytes: de sobra contra fuerza bruta y barato en un sobre que viaja por
/// BLE, donde cada byte se paga en fragmentos.
const int sosSecretBytes = 16;

/// Secreto nuevo para un SOS. Random.secure() o nada: un secreto predecible
/// es exactamente el agujero que esto cierra.
String newSosSecret() {
  final rnd = Random.secure();
  final bytes =
      Uint8List.fromList(List.generate(sosSecretBytes, (_) => rnd.nextInt(256)));
  return base64Url.encode(bytes);
}

/// Huella pública del secreto. Es lo único que viaja en el SOS.
String sosCommitmentFor(String secret) =>
    sha256.convert(utf8.encode(secret)).toString().substring(0, 32);

/// ¿Este `sosCancel` lo emitió de verdad quien lanzó el SOS?
///
/// [commitment] es la huella que venía en el SOS de esa persona; [secret] el
/// que llega ahora en la cancelación.
///
/// Sin huella conocida se RECHAZA: si este equipo nunca oyó el SOS original,
/// no tiene con qué comprobar nada, y ante la duda es preferible una alarma
/// que sigue sonando de más a una persona a la que dejamos de buscar. Es la
/// misma razón por la que un SOS se releva aunque no entendamos su canal.
bool sosCancelIsAuthentic({String? commitment, String? secret}) {
  if (commitment == null || commitment.isEmpty) return false;
  if (secret == null || secret.isEmpty) return false;
  return sosCommitmentFor(secret) == commitment;
}

/// Huellas de los SOS que este equipo ha oído, por senderId.
///
/// Solo se abre con un SOS que va a sonar: uno que nadie vio no puede impedir
/// que se apague la alarma.
///
/// Cada huella es un SOS distinto. El nombre y el senderId son datos sin
/// probar, así que dos huellas con el mismo senderId no se reemplazan: cada una
/// se cierra con su propio secreto, y la persona deja de pedir auxilio cuando
/// no le queda ninguna abierta. No caducan porque la alarma y la marca del mapa
/// tampoco: si se olvidara una huella antes que su alarma, nadie podría
/// comprobar quién la apaga.
class SosCommitments {
  /// Tope por remitente, para que nadie llene la memoria. Un teléfono usa la
  /// misma huella mientras dure su SOS; ocho es de sobra.
  static const int maxPerSender = 8;

  /// Hueco de los SOS que nadie puede cerrar: los que llegan sin huella y los
  /// que ya no caben.
  static const _unclosable = '';

  /// senderId → huella → ¿sigue abierto?
  final Map<String, Map<String, bool>> _bySender = {};

  /// Registra la huella del SOS de [senderId]. Devuelve si ese SOS sigue
  /// abierto: false es una copia atrasada de uno que ya se canceló.
  bool remember(String senderId, String? commitment) {
    final heard = _bySender.putIfAbsent(senderId, () => {});
    final key = commitment ?? _unclosable;
    if (heard.containsKey(key)) return heard[key]!;
    _makeRoom(heard);
    // Lleno de SOS abiertos: no se suelta ninguno para hacer sitio. El que no
    // cabe queda como imposible de cerrar, que es equivocarse hacia el lado de
    // seguir buscando a la persona.
    heard[heard.length >= maxPerSender ? _unclosable : key] = true;
    return true;
  }

  /// ¿[secret] es el de algún SOS oído de [senderId]?
  bool accepts(String senderId, String? secret) =>
      _bySender[senderId]?.keys.any(
          (c) => sosCancelIsAuthentic(commitment: c, secret: secret)) ??
      false;

  /// Suelta el cerrado más antiguo si no cabe otro. Los abiertos, nunca.
  static void _makeRoom(Map<String, bool> heard) {
    if (heard.length < maxPerSender) return;
    for (final key in heard.keys) {
      if (heard[key]!) continue;
      heard.remove(key);
      return;
    }
  }

  /// Cierra el SOS de [senderId] que abrió [secret], y solo ese. Devuelve si
  /// estaba abierto.
  ///
  /// Uno que aún no se oyó también queda cerrado: alguien puede traerlo después
  /// de la cancelación. Nadie puede cerrar así el SOS de otra persona, porque
  /// hace falta su secreto.
  bool close(String senderId, String? secret) {
    if (secret == null || secret.isEmpty) return false;
    final heard = _bySender.putIfAbsent(senderId, () => {});
    final key = sosCommitmentFor(secret);
    final wasOpen = heard[key] ?? false;
    if (!heard.containsKey(key)) {
      _makeRoom(heard);
      if (heard.length >= maxPerSender) return false;
    }
    heard[key] = false;
    return wasOpen;
  }

  /// ¿Le queda a [senderId] algún SOS sin cancelar?
  bool isCalling(String senderId) =>
      _bySender[senderId]?.values.any((open) => open) ?? false;
}

/// Lee un campo del payload EN CLARO del canal de emergencia.
///
/// El store-and-forward decide si suelta un SOS antes de saber de qué canal
/// es (lleva mensajes de canales que no son suyos, y eso es deliberado: un
/// nodo tiene que poder transportar el grito de alguien con quien no comparte
/// clave). Para el canal de emergencia, que va en claro por diseño, el campo
/// se puede leer sin descifrar nada.
///
/// Si el payload viene cifrado —cualquier otro canal— esto devuelve null y la
/// cancelación no se acepta. Correcto: ahí el AAD ya liga la cabecera al
/// contenido y un tercero no puede fabricar el sobre.
String? emergencyStringField(List<int> payload, String key) {
  try {
    final decoded = jsonDecode(utf8.decode(payload));
    if (decoded is! Map) return null;
    final v = decoded[key];
    return v is String && v.isNotEmpty ? v : null;
  } catch (_) {
    return null;
  }
}
