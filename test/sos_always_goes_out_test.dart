import 'dart:async';
import 'dart:io';
import 'dart:typed_data';

import 'package:flutter_test/flutter_test.dart';
import 'package:nuvok/core/nuvok_library.dart';
import 'package:nuvok/modules/maps/location_service.dart';
import 'package:nuvok/modules/mesh/mesh_channel.dart';
import 'package:nuvok/modules/mesh/mesh_envelope.dart';
import 'package:nuvok/modules/mesh/mesh_identity.dart';
import 'package:nuvok/modules/mesh/mesh_service.dart';
import 'package:nuvok/modules/mesh/mesh_transport.dart';
import 'package:nuvok/modules/mesh/sos_auth.dart';

/// La pantalla decía «SOS ACTIVO, seguimos emitiendo» sin que saliera un solo
/// paquete: el SOS esperaba a la ubicación, y si pedirla lanzaba (Linux) o no
/// contestaba nunca (diálogo de permiso abierto), no se emitía jamás.
class _FakeTransport implements MeshTransport {
  final _out = <Uint8List>[];
  final _ctrl = StreamController<Uint8List>.broadcast();

  List<MeshEnvelope> get sos => _out
      .map(MeshEnvelope.decode)
      .whereType<MeshEnvelope>()
      .where((e) => e.type == MeshType.sos)
      .toList();

  @override
  String get name => 'fake';
  bool get available => true;
  @override
  Stream<Uint8List> get onData => _ctrl.stream;
  @override
  Future<void> start() async {}
  @override
  Future<void> stop() async {}
  @override
  Future<void> send(Uint8List data) async => _out.add(data);
}

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();

  late Directory tmp;
  late _FakeTransport transport;
  late MeshService mesh;

  Future<Map<String, dynamic>> payloadOf(MeshEnvelope e) async =>
      (await openPayload(e.payload, MeshChannel.emergency))!;

  setUp(() async {
    await NuvokLibrary.init();
    tmp = await Directory.systemTemp.createTemp('nuvok_sos_sale');
    transport = _FakeTransport();
    mesh = MeshService.forTest(
      dirPath: tmp.path,
      transports: [transport],
      identity: MeshIdentity.create('Yo'),
    );
    await mesh.start();
  });

  tearDown(() async {
    LocationService.debugCurrent = null;
    if (mesh.sosActive.value) await mesh.cancelSos();
    await mesh.stop();
    if (tmp.existsSync()) tmp.deleteSync(recursive: true);
  });

  test('sin lector de ubicación en el equipo, el SOS sale', () async {
    // Sin costura: aquí no hay plugin de ubicación, igual que en Linux.
    await mesh.startSos(note: 'atrapada');
    expect(transport.sos, hasLength(1));
    expect(mesh.sosHasPosition.value, isFalse);
  });

  test('pedir la ubicación nunca lanza: devuelve «no disponible»', () async {
    expect(await LocationService.ensurePermission(), LocationStatus.unavailable);
    expect((await LocationService.current()).status,
        LocationStatus.unavailable);
  });

  test('con el diálogo de permiso sin contestar, el SOS sale enseguida',
      () async {
    LocationService.debugCurrent = () => Completer<LocationResult>().future;
    await mesh.startSos().timeout(const Duration(seconds: 5));
    expect(transport.sos, hasLength(1));
  });

  test('si la ubicación llega tarde, sale otro SOS ya con coordenadas',
      () async {
    final gps = Completer<LocationResult>();
    LocationService.debugCurrent = () => gps.future;
    await mesh.startSos();
    expect((await payloadOf(transport.sos.single)).containsKey('lat'), isFalse);

    gps.complete(LocationResult(
        LocationStatus.ok, debugPosition(lat: 15.49, lon: -88.01)));
    await Future<void>.delayed(const Duration(milliseconds: 100));

    expect(transport.sos, hasLength(2));
    expect((await payloadOf(transport.sos.last))['lat'], closeTo(15.49, 0.001));
    expect(mesh.sosHasPosition.value, isTrue);
  });

  test('si se canceló mientras tanto, la ubicación tardía no revive el SOS',
      () async {
    final gps = Completer<LocationResult>();
    LocationService.debugCurrent = () => gps.future;
    await mesh.startSos();
    await mesh.cancelSos();

    gps.complete(
        LocationResult(LocationStatus.ok, debugPosition(lat: 1, lon: 2)));
    await Future<void>.delayed(const Duration(milliseconds: 100));

    expect(transport.sos, hasLength(1));
    expect(mesh.sosHasPosition.value, isFalse);
  });

  test('cambiar de radio o de nombre no cancela un SOS en curso', () async {
    LocationService.debugCurrent =
        () async => LocationResult(LocationStatus.unavailable);
    await mesh.startSos(note: 'atrapada');
    final first = await payloadOf(transport.sos.last);

    await mesh.setIdentity('Otro nombre');

    expect(mesh.sosActive.value, isTrue);
    expect(transport.sos, hasLength(2));
    final second = await payloadOf(transport.sos.last);
    expect(second['note'], 'atrapada');
    expect(second[sosCommitmentKey], first[sosCommitmentKey],
        reason: 'es el mismo SOS: la misma persona debe poder apagarlo');
  });
}
