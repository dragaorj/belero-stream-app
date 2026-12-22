// Confere o app aberto sem ninguém olhando: lê os textos da tela, clica neles e abre o vídeo gravado. Só para a máquina de teste do GitHub.
//   prova ve <foto.png>            fotografa a tela e escreve as janelas do app e os textos
//   prova clica <foto.png> <regex> clica no primeiro texto que combina
//   prova video <arquivo>          duração, tamanho e se dá para ler os quadros
import AppKit
import AVFoundation
import Vision
let a = CommandLine.arguments
func sai(_ t: String) -> Never { print("FALHOU: " + t); exit(1) }
struct Achado { let t: String; let p: CGPoint }
func le(_ foto: String) -> [Achado] {
	let p = Process(); p.executableURL = URL(fileURLWithPath: "/usr/sbin/screencapture"); p.arguments = ["-x", foto]
	try? p.run(); p.waitUntilExit()
	guard let im = NSImage(contentsOfFile: foto)?.cgImage(forProposedRect: nil, context: nil, hints: nil) else { sai("sem foto da tela") }
	let r = VNRecognizeTextRequest(); r.recognitionLevel = .accurate; r.recognitionLanguages = ["pt-BR", "en-US"]; r.usesLanguageCorrection = false
	do { try VNImageRequestHandler(cgImage: im).perform([r]) } catch { sai("leitura: \(error)") }
	let b = CGDisplayBounds(CGMainDisplayID())
	return (r.results ?? []).compactMap { o in
		guard let c = o.topCandidates(1).first else { return nil }
		return Achado(t: c.string, p: CGPoint(x: o.boundingBox.midX * b.width, y: (1 - o.boundingBox.midY) * b.height))
	}
}
switch a.count > 2 ? a[1] : "" {
case "ve":
	for w in CGWindowListCopyWindowInfo([.optionOnScreenOnly], kCGNullWindowID) as? [[String: Any]] ?? [] {
		let dono = w[kCGWindowOwnerName as String] as? String ?? "", l = w[kCGWindowBounds as String] as? [String: Double] ?? [:]
		if !["Dock", "Window Server", "Control Center", "SystemUIServer", "Wallpaper"].contains(dono) { print("janela de \(dono): \(Int(l["Width"] ?? 0))x\(Int(l["Height"] ?? 0)) em \(Int(l["X"] ?? 0)),\(Int(l["Y"] ?? 0))") }
	}
	print("textos: " + le(a[2]).map { $0.t }.joined(separator: " | "))
case "clica":
	let v = le(a[2])
	guard let q = v.first(where: { $0.t.range(of: a[3], options: [.regularExpression, .caseInsensitive]) != nil }) else { sai("não achei \(a[3]) na tela") }
	for t in [CGEventType.mouseMoved, .leftMouseDown, .leftMouseUp] {
		CGEvent(mouseEventSource: nil, mouseType: t, mouseCursorPosition: q.p, mouseButton: .left)?.post(tap: .cghidEventTap)
		usleep(120000)
	}
	print("cliquei em \"\(q.t)\" (\(Int(q.p.x)),\(Int(q.p.y)))")
case "video":
	let v = AVURLAsset(url: URL(fileURLWithPath: a[2])), fim = DispatchSemaphore(value: 0)
	Task {
		do {
			let d = try await v.load(.duration).seconds, vs = try await v.loadTracks(withMediaType: .video), sons = try await v.loadTracks(withMediaType: .audio)
			guard let t = vs.first else { sai("sem imagem no vídeo") }
			let s = try await t.load(.naturalSize), r = try AVAssetReader(asset: v), o = AVAssetReaderTrackOutput(track: t, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA])
			r.add(o); r.startReading(); var n = 0; while o.copyNextSampleBuffer() != nil { n += 1 }
			print("vídeo: \(Int(s.width))x\(Int(s.height)), \(String(format: "%.1f", d)) s, \(n) quadros lidos, \(sons.count) som" + (r.status == .completed && n > 0 ? "" : " FALHOU"))
		} catch { print("FALHOU: \(error)") }
		fim.signal()
	}
	fim.wait()
default: sai("uso: prova ve|clica|video ...")
}
