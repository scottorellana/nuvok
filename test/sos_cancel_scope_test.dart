import 'dart:async';
import 'dart:io';
import 'dart:typed_data';

import 'package:flutter_test/flutter_test.dart';
import 'package:nuvok/modules/emergency/sos_alarm.dart';
import 'package:nuvok/modules/maps/location_service.dart';
import 'package:nuvok/modules/mesh/mesh_channel.dart';
import 'package:nuvok/modules/mesh/mesh_envelope.dart';
import 'package:nuvok/modules/mesh/mesh_identity.dart';
import 'package:nuvok/modules/mesh/mesh_service.dart';
import 'package:nuvok/modules/mesh/mesh_transport.dart';
import 'package:nuvok/modules/mesh/position_store.dart';
import 'package:nuvok/modules/mesh/sos_auth.dart';

/// Un SOS solo lo cierra quien lo abrió, y quien lo abrió siempre puede
/// cerrarlo: también si lo pidió dos veces o si el teléfono se reinició.
class _FakeTransport implements MeshTransport {
  final _out = <Uint8List>[];
  final _ctrl = StreamController<Uint8List>.broadcast();

  void inject(Uint8List d) => _ctrl.add(d);
  Iterable<MeshEnvelope> of(MeshType t) => _out
      .map(MeshEnvelope.decode)
      .whereType<MeshEnvelope>()
      .where((e) => e.type == t);

  @override
  String get name => 'fake';
  bool get available => true;
  @override
  Stream<Uint8List> get onData => _ctrl.stream;

  /// Como una radio de verdad: apagada no emite, y tarda en apagarse.
  bool _on = false;
  Duration stopTakes = Duration.zero;
  Future<void>? startHangs;
  int sendTakesMs = 0;

  @override
  Future<void> start() async {
    if (startHangs != null) await startHangs;
    _on = true;
  }

  @override
  Future<void> stop() async {
    _on = false;
    await Future<void>.delayed(stopTakes);
  }

  @override
  Future<void> send(Uint8List data) async {
    if (sendTakesMs > 0) {
      await Future<void>.delayed(Duration(milliseconds: sendTakesMs));
    }
    if (_on) _out.add(data);
  }
}

class _BrokenRadio extends _FakeTransport {
  @override
  String get name => 'rota';
  @override
  Future<void> start() async => throw StateError('sin Bluetooth');
}

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();

  late Directory tmp;
  late _FakeTransport transport;
  late MeshService mesh;

  MeshService open(String name) => MeshService.forTest(
        dirPath: tmp.path,
        transports: [transport],
        identity: MeshIdentity.load(tmp.path) ?? MeshIdentity.create(name),
      );

  setUp(() async {
    LocationService.debugCurrent =
        () async => LocationResult(LocationStatus.unavailable);
    tmp = await Directory.systemTemp.createTemp('nuvok_sos_cancel');
    transport = _FakeTransport();
    mesh = open('Yo');
    await mesh.start();
  });

  tearDown(() async {
    LocationService.debugCurrent = null;
    SosAlarmController.instance.silenceAll();
    await mesh.stop();
    if (tmp.existsSync()) tmp.deleteSync(recursive: true);
  });

  Future<void> settle() =>
      Future<void>.delayed(const Duration(milliseconds: 100));

  Future<void> hear(
      String sender, MeshType type, Map<String, dynamic> body) async {
    transport.inject(MeshEnvelope(
      msgId: MeshEnvelope.newMsgId(),
      channelId: MeshChannel.emergency.id,
      senderId: sender,
      senderName: 'Vecina',
      type: type,
      hopLimit: 5,
      timestampMs: DateTime.now().millisecondsSinceEpoch,
      payload: await sealPayload(body, MeshChannel.emergency),
    ).encode());
    await settle();
  }

  Map<String, dynamic> call(String secret) => {
        'lat': 15.49,
        'lon': -88.01,
        'note': 'atrapada',
        sosCommitmentKey: sosCommitmentFor(secret),
      };

  bool ringing(String id) =>
      SosAlarmController.instance.alerts.any((a) => a.id == id);
  bool onMap(String id) => PositionStore.instance.peers.value[id]!.isSos;

  test('cancelar otro SOS con su mismo nombre no calla a la vecina', () async {
    const id = 'aaaaaaaaaaaaaaaa';
    final suyo = newSosSecret();
    final otro = newSosSecret();
    await hear(id, MeshType.sos, call(suyo));
    await hear(id, MeshType.sos, call(otro));

    await hear(id, MeshType.sosCancel, {sosSecretKey: otro});
    expect(ringing(id), isTrue);
    expect(onMap(id), isTrue);

    await hear(id, MeshType.sosCancel, {sosSecretKey: suyo});
    expect(ringing(id), isFalse);
    expect(onMap(id), isFalse);
  });

  test('reiniciar mi malla no me deja sin poder comprobar su cancelación',
      () async {
    const id = 'bbbbbbbbbbbbbbbb';
    final suyo = newSosSecret();
    await hear(id, MeshType.sos, call(suyo));
    await mesh.setIdentity('Otro nombre');
    await hear(id, MeshType.sosCancel, {sosSecretKey: suyo});
    expect(ringing(id), isFalse);
  });

  test('una copia atrasada de un SOS cancelado no vuelve a sonar', () async {
    const id = 'cccccccccccccccc';
    final suyo = newSosSecret();
    await hear(id, MeshType.sos, call(suyo));
    await hear(id, MeshType.sosCancel, {sosSecretKey: suyo});
    await hear(id, MeshType.sos, call(suyo));
    expect(ringing(id), isFalse);
    expect(onMap(id), isFalse);
  });

  test('un SOS que no sonó no impide apagar el que sí', () async {
    const id = 'dddddddddddddddd';
    final suyo = newSosSecret();
    await hear(id, MeshType.sos, call(suyo));
    // Un canal que este equipo no conoce: se releva, pero no hay alarma.
    transport.inject(MeshEnvelope(
      msgId: MeshEnvelope.newMsgId(),
      channelId: '0123456789abcdef',
      senderId: id,
      senderName: 'Vecina',
      type: MeshType.sos,
      hopLimit: 5,
      timestampMs: DateTime.now().millisecondsSinceEpoch,
      payload: Uint8List.fromList([1, 2, 3]),
    ).encode());
    await settle();
    await hear(id, MeshType.sosCancel, {sosSecretKey: suyo});
    expect(ringing(id), isFalse);
  });

  Future<List<String>> field(MeshType type, String key) async => [
        for (final e in transport.of(type))
          (await openPayload(e.payload, MeshChannel.emergency))![key] as String
      ];
  Future<Set<String>> opened() async =>
      (await field(MeshType.sos, sosCommitmentKey)).toSet();
  Future<Set<String>> closed() async => (await field(
          MeshType.sosCancel, sosSecretKey))
      .map(sosCommitmentFor)
      .toSet();

  test('pedir SOS dos veces es el mismo SOS', () async {
    await mesh.startSos(note: 'atrapada');
    await mesh.startSos(note: 'BALIZA');
    await mesh.sendLastPositionBurst(lat: 1, lon: 2);
    expect(await opened(), hasLength(1));
    await mesh.cancelSos();
    expect(await closed(), await opened());
  });

  test('tras reiniciar el teléfono, cancelar cierra también el SOS de antes',
      () async {
    await mesh.startSos(note: 'atrapada');
    await mesh.stop(); // el teléfono se apagó sin cancelar

    mesh = open('Yo');
    await mesh.start();
    await mesh.startSos(note: 'sigo aquí');
    await mesh.cancelSos();
    expect(await opened(), hasLength(2));
    expect(await closed(), await opened());
  });

  test('quien no oyó una cancelación se pone al día con la siguiente',
      () async {
    await mesh.startSos();
    await mesh.cancelSos();
    transport._out.clear(); // aquel vecino no estaba al alcance
    await mesh.startSos();
    await mesh.cancelSos();
    expect(await closed(), hasLength(2));
  });

  test('un secreto ya revelado nunca se usa en otro SOS, ni sin disco',
      () async {
    final away = Directory('${tmp.path}_fuera');
    await mesh.startSos();
    tmp.renameSync(away.path); // la SD se salió justo al cancelar
    await mesh.cancelSos();
    away.renameSync(tmp.path);
    final revelado = await closed();
    transport._out.clear();

    await mesh.startSos();
    expect((await opened()).intersection(revelado), isEmpty);
    await mesh.stop();
    mesh = open('Yo');
    await mesh.start();
    transport._out.clear();
    await mesh.startSos();
    expect((await opened()).intersection(revelado), isEmpty);
  });

  test('cancelar con la malla reiniciándose sale en cuanto vuelve', () async {
    await mesh.startSos();
    final restart = mesh.setIdentity('Otro nombre');
    await mesh.cancelSos();
    await restart;
    expect(mesh.sosActive.value, isFalse);
    expect(await closed(), await opened());
  });

  test('cancelar mientras la radio se apaga no se pierde', () async {
    transport.stopTakes = const Duration(milliseconds: 150);
    await mesh.startSos();
    final restart = mesh.setIdentity('Otro nombre');
    await Future<void>.delayed(const Duration(milliseconds: 40));
    expect(mesh.sosActive.value, isTrue,
        reason: 'el botón «estoy a salvo» sigue a la vista');
    await mesh.cancelSos();
    await restart;
    expect(mesh.sosActive.value, isFalse);
    expect(await closed(), await opened());
  });

  test('pedir SOS mientras la radio se apaga sale en cuanto vuelve', () async {
    transport.stopTakes = const Duration(milliseconds: 150);
    final restart = mesh.setIdentity('Otro nombre');
    await Future<void>.delayed(const Duration(milliseconds: 40));
    await mesh.startSos();
    await restart;
    expect(mesh.sosActive.value, isTrue);
    expect(transport.of(MeshType.sos), isNotEmpty);
  });

  test('una radio que tarda en arrancar no apaga el SOS ni lo retrasa un ciclo',
      () async {
    await mesh.startSos();
    transport._out.clear();
    final ready = Completer<void>();
    transport.startHangs = ready.future;
    final restart = mesh.setIdentity('Otro nombre');
    await settle();
    expect(mesh.sosActive.value, isTrue);
    expect(transport.of(MeshType.sos), isEmpty);
    ready.complete();
    await restart;
    expect(transport.of(MeshType.sos), isNotEmpty);
  });

  test('una radio rota no deja mudas a las demás', () async {
    await mesh.stop();
    mesh = MeshService.forTest(
      dirPath: tmp.path,
      transports: [_BrokenRadio(), transport],
      identity: MeshIdentity.create('Yo'),
    );
    await mesh.startSos();
    expect(mesh.running.value, isTrue);
    expect(transport.of(MeshType.sos), hasLength(1));
  });

  test('volver a pedir auxilio detiene las cancelaciones que faltan', () async {
    for (var i = 0; i < 4; i++) {
      await mesh.startSos();
      await mesh.cancelSos();
    }
    transport._out.clear();
    await mesh.startSos();
    transport.sendTakesMs = 20;
    final cancel = mesh.cancelSos(); // sin querer
    await Future<void>.delayed(const Duration(milliseconds: 30));
    await mesh.startSos();
    await cancel;
    final last = transport._out
        .map(MeshEnvelope.decode)
        .whereType<MeshEnvelope>()
        .lastWhere((e) => e.type == MeshType.sos || e.type == MeshType.sosCancel);
    expect(last.type, MeshType.sos);
  });

  test('un SOS mal formado suena o no cuenta, pero no impide cancelar',
      () async {
    const id = 'eeeeeeeeeeeeeeee';
    final suyo = newSosSecret();
    await hear(id, MeshType.sos, {...call(suyo), 'lat': 'x', 'note': 7});
    expect(ringing(id), isTrue);
    await hear(id, MeshType.sosCancel, {sosSecretKey: suyo});
    expect(ringing(id), isFalse);
  });

  test('la copia atrasada de un SOS cancelado no abre ni el diálogo', () async {
    const id = 'ffffffffffffffff';
    final suyo = newSosSecret();
    final shown = <MeshType>[];
    final sub = mesh.events.listen((e) => shown.add(e.envelope.type));
    // La cancelación puede llegar antes que el SOS que alguien traía.
    await hear(id, MeshType.sosCancel, {sosSecretKey: suyo});
    await hear(id, MeshType.sos, call(suyo));
    await sub.cancel();
    expect(shown, isNot(contains(MeshType.sos)));
    expect(ringing(id), isFalse);
  });

  test('sin almacenamiento tras un reinicio, el SOS sale y se puede cancelar',
      () async {
    final real = mesh.identity!;
    await mesh.stop();
    mesh = open('Yo')..identity = null;
    final away = Directory('${tmp.path}_fuera');
    tmp.renameSync(away.path);
    File(tmp.path).writeAsStringSync('x');
    await mesh.startSos();
    expect(transport.of(MeshType.sos), hasLength(1));

    File(tmp.path).deleteSync();
    away.renameSync(tmp.path);
    await mesh.cancelSos();
    expect(await closed(), await opened());
    expect(transport.of(MeshType.sosCancel).first.senderId,
        transport.of(MeshType.sos).first.senderId);
    expect(mesh.identity!.id, real.id, reason: 'vuelve a ser quien era');
    expect(MeshIdentity.load(tmp.path)!.id, real.id);
  });

  test('con la malla parada y sin disco, el SOS sale igual', () async {
    await mesh.stop();
    mesh = open('Yo');
    tmp.deleteSync(recursive: true);
    File(tmp.path).writeAsStringSync('x'); // no se puede crear la carpeta
    await mesh.startSos();
    expect(transport.of(MeshType.sos), hasLength(1));
    File(tmp.path).deleteSync();
  });
}
